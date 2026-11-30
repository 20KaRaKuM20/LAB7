#include "InterpolationTask.h"

#include <algorithm>
#include <cmath>
#include <numeric>
#include <stdexcept>
#include <string>
#include <utility>

namespace interp {

InterpolationTask::InterpolationTask(const std::vector<double>& xs, const std::vector<double>& ys) {
    // 1. Узгодженість розмірів та порожній набір.
    if (xs.size() != ys.size()) {
        throw std::invalid_argument("xs and ys must have the same size (" +
                                    std::to_string(xs.size()) + " vs " +
                                    std::to_string(ys.size()) + ")");
    }
    if (xs.empty()) {
        throw std::invalid_argument("Node set is empty");
    }
    // 2. Кількість вузлів.
    if (xs.size() < kMinNodes || xs.size() > kMaxNodes) {
        throw NodeCountException("InterpolationTask", xs.size(), kMinNodes, kMaxNodes);
    }
    // 3. NaN/Inf та дублікати абсцис (функція бібліотеки ЛР №4, тепер з винятками).
    validateNodes(xs.data(), ys.data(), xs.size());

    // 4. Сортування за x у локальних змінних (члени ще не змінено).
    std::vector<std::size_t> order(xs.size());
    std::iota(order.begin(), order.end(), std::size_t{0});
    std::sort(order.begin(), order.end(),
              [&xs](std::size_t a, std::size_t b) { return xs[a] < xs[b]; });

    std::vector<double> sortedX;
    std::vector<double> sortedY;
    sortedX.reserve(xs.size());
    sortedY.reserve(ys.size());
    for (std::size_t idx : order) {
        sortedX.push_back(xs[idx]);
        sortedY.push_back(ys[idx]);
    }
    // 5. Фіксація (переміщення vector - noexcept).
    xs_ = std::move(sortedX);
    ys_ = std::move(sortedY);
}

InterpolationTask& InterpolationTask::operator=(const InterpolationTask& other) {
    if (this != &other) {
        InterpolationTask temp(other); // може кинути std::bad_alloc - *this не змінено
        swap(temp);                    // noexcept
    }
    return *this;
}

std::size_t InterpolationTask::size() const noexcept { return xs_.size(); }
double InterpolationTask::minX() const noexcept { return xs_.front(); }
double InterpolationTask::maxX() const noexcept { return xs_.back(); }
const std::vector<double>& InterpolationTask::xs() const noexcept { return xs_; }
const std::vector<double>& InterpolationTask::ys() const noexcept { return ys_; }

double InterpolationTask::nodeX(std::size_t index) const {
    if (index >= xs_.size()) {
        throw std::out_of_range("Node index " + std::to_string(index) +
                                " is out of range [0, " + std::to_string(xs_.size()) + ")");
    }
    return xs_[index];
}

double InterpolationTask::nodeY(std::size_t index) const {
    if (index >= ys_.size()) {
        throw std::out_of_range("Node index " + std::to_string(index) +
                                " is out of range [0, " + std::to_string(ys_.size()) + ")");
    }
    return ys_[index];
}

bool InterpolationTask::checkInvariants() const noexcept {
    if (xs_.size() != ys_.size()) return false;                          // I1
    if (xs_.size() < kMinNodes || xs_.size() > kMaxNodes) return false;  // I2
    for (std::size_t i = 0; i < xs_.size(); ++i) {                       // I3
        if (!std::isfinite(xs_[i]) || !std::isfinite(ys_[i])) return false;
    }
    for (std::size_t i = 0; i + 1 < xs_.size(); ++i) {                   // I4
        if (!(xs_[i] < xs_[i + 1])) return false;
    }
    return true;
}

double InterpolationTask::evaluate(double x, InterpolationMode mode) const {
    switch (mode) {
    case InterpolationMode::Linear:
        return linearInterpolation(xs_.data(), ys_.data(), xs_.size(), x);
    case InterpolationMode::Lagrange:
        return lagrange(xs_.data(), ys_.data(), xs_.size(), x);
    }
    throw std::invalid_argument("Unknown interpolation mode");
}

std::vector<double> InterpolationTask::evaluateMany(const std::vector<double>& queries,
                                                    InterpolationMode mode) const {
    std::vector<double> result(queries.size());
    if (queries.empty()) return result;
    interpolate(xs_.data(), ys_.data(), xs_.size(), queries.data(), queries.size(),
                result.data(), result.size(), static_cast<int>(mode));
    return result;
}

void InterpolationTask::replaceNodes(const std::vector<double>& xs, const std::vector<double>& ys) {
#ifdef INTERP_INJECT_FAULT
    // НАВМИСНА ПОМИЛКА (негативний самоконтроль): стан змінюється ДО перевірки.
    xs_ = xs;
    ys_ = ys;
    InterpolationTask temp(xs, ys);
    swap(temp);
#else
    // Етап 1-2 (prepare): перевірка та сортування нового набору в тимчасовому об'єкті.
    // Будь-який виняток тут залишає *this без змін.
    InterpolationTask temp(xs, ys);
    // Етап 3 (commit): обмін вмістом - noexcept.
    swap(temp);
#endif
}

void InterpolationTask::addNode(double x, double y) {
    if (size() + 1 > kMaxNodes) {
        throw NodeCountException("InterpolationTask::addNode", size() + 1, kMinNodes, kMaxNodes);
    }
    if (!std::isfinite(x)) throw InvalidNodeValueException("x", size(), x);
    if (!std::isfinite(y)) throw InvalidNodeValueException("y", size(), y);

    const auto pos = std::lower_bound(xs_.begin(), xs_.end(), x);
    const auto idx = static_cast<std::size_t>(pos - xs_.begin());
    if (pos != xs_.end() && std::fabs(*pos - x) < kDuplicateEps) {
        throw DuplicateAbscissaException(idx, size(), x);
    }
    if (idx > 0 && std::fabs(xs_[idx - 1] - x) < kDuplicateEps) {
        throw DuplicateAbscissaException(idx - 1, size(), x);
    }

    // Prepare: копії з новим вузлом.
    InterpolationTask temp(*this);
    temp.xs_.insert(temp.xs_.begin() + static_cast<std::ptrdiff_t>(idx), x);
    temp.ys_.insert(temp.ys_.begin() + static_cast<std::ptrdiff_t>(idx), y);
    // Commit.
    swap(temp);
}

void InterpolationTask::setNodeValue(std::size_t index, double y) {
    if (index >= size()) {
        throw std::out_of_range("Node index " + std::to_string(index) +
                                " is out of range [0, " + std::to_string(size()) + ")");
    }
    if (!std::isfinite(y)) throw InvalidNodeValueException("y", index, y);
    ys_[index] = y; // присвоєння double - не генерує винятків
}

void InterpolationTask::removeNode(std::size_t index) {
    if (index >= size()) {
        throw std::out_of_range("Node index " + std::to_string(index) +
                                " is out of range [0, " + std::to_string(size()) + ")");
    }
    if (size() - 1 < kMinNodes) {
        throw NodeCountException("InterpolationTask::removeNode", size() - 1, kMinNodes, kMaxNodes);
    }
    // vector::erase для double не генерує винятків, обидва виклики виконуються разом.
    xs_.erase(xs_.begin() + static_cast<std::ptrdiff_t>(index));
    ys_.erase(ys_.begin() + static_cast<std::ptrdiff_t>(index));
}

void InterpolationTask::swap(InterpolationTask& other) noexcept {
    xs_.swap(other.xs_);
    ys_.swap(other.ys_);
}

} // namespace interp
