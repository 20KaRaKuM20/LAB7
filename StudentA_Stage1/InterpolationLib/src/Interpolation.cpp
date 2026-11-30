#include "Interpolation.h"

#include <algorithm>
#include <cmath>
#include <numeric>
#include <stdexcept>
#include <string>
#include <vector>

namespace interp {

namespace {

void requireFiniteResult(double value, const char* operation) {
    if (!std::isfinite(value)) {
        throw std::overflow_error(std::string(operation) +
                                  ": result is not a finite number (overflow)");
    }
}

} // namespace

void validateNodes(const double* xs, const double* ys, std::size_t n) {
    if (xs == nullptr || ys == nullptr) {
        throw std::invalid_argument("Node arrays must not be null");
    }
    if (n == 0) {
        throw std::invalid_argument("Node set is empty");
    }
    if (n > kMaxNodesTotal) {
        throw NodeCountException("node set", n, 1, kMaxNodesTotal);
    }
    for (std::size_t i = 0; i < n; ++i) {
        if (!std::isfinite(xs[i])) throw InvalidNodeValueException("xs", i, xs[i]);
        if (!std::isfinite(ys[i])) throw InvalidNodeValueException("ys", i, ys[i]);
    }
    // Пошук дублікатів за O(n log n): сортуємо індекси за x і порівнюємо сусідні.
    std::vector<std::size_t> order(n);
    std::iota(order.begin(), order.end(), std::size_t{0});
    std::stable_sort(order.begin(), order.end(),
                     [xs](std::size_t a, std::size_t b) { return xs[a] < xs[b]; });
    for (std::size_t k = 0; k + 1 < n; ++k) {
        const std::size_t a = order[k];
        const std::size_t b = order[k + 1];
        if (std::fabs(xs[a] - xs[b]) < kDuplicateEps) {
            throw DuplicateAbscissaException(std::min(a, b), std::max(a, b), xs[a]);
        }
    }
}

void validateQueryPoint(double x) {
    if (!std::isfinite(x)) {
        throw std::domain_error("Query point x must be finite, got " + std::to_string(x));
    }
}

double lagrange(const double* xs, const double* ys, std::size_t n, double x) {
    validateNodes(xs, ys, n);
    if (n > kMaxLagrangeNodes) {
        throw NodeCountException("Lagrange interpolation", n, 1, kMaxLagrangeNodes);
    }
    validateQueryPoint(x);
    if (n == 1) return ys[0];

    double result = 0.0;
    for (std::size_t i = 0; i < n; ++i) {
        double term = ys[i];
        for (std::size_t j = 0; j < n; ++j) {
            if (i == j) continue;
            term *= (x - xs[j]) / (xs[i] - xs[j]); // знаменник != 0: дублікати виключено
        }
        result += term;
    }
    requireFiniteResult(result, "Lagrange interpolation");
    return result;
}

double linearInterpolation(const double* xs, const double* ys, std::size_t n, double x) {
    validateNodes(xs, ys, n);
    if (n < kMinLinearNodes) {
        throw NodeCountException("linear interpolation", n, kMinLinearNodes, kMaxNodesTotal);
    }
    for (std::size_t i = 0; i + 1 < n; ++i) {
        if (!(xs[i] < xs[i + 1])) {
            throw std::invalid_argument("Linear interpolation requires strictly increasing xs");
        }
    }
    validateQueryPoint(x);
    if (x < xs[0] || x > xs[n - 1]) {
        throw std::out_of_range("Point x = " + std::to_string(x) + " is outside [" +
                                std::to_string(xs[0]) + ", " + std::to_string(xs[n - 1]) +
                                "]: linear interpolation does not support extrapolation");
    }

    // Бінарний пошук відрізка [xs[i], xs[i+1]], що містить x.
    const double* it = std::upper_bound(xs, xs + n, x);
    std::size_t i = (it == xs + n) ? n - 2 : static_cast<std::size_t>(it - xs) - 1;
    if (i > n - 2) i = n - 2;

    const double t = (x - xs[i]) / (xs[i + 1] - xs[i]);
    const double result = ys[i] + t * (ys[i + 1] - ys[i]);
    requireFiniteResult(result, "linear interpolation");
    return result;
}

std::size_t interpolate(const double* xs, const double* ys, std::size_t n,
                        const double* query_xs, std::size_t m,
                        double* out_ys, std::size_t out_cap, int mode) {
    if (query_xs == nullptr || out_ys == nullptr) {
        throw std::invalid_argument("Query and output arrays must not be null");
    }
    if (m == 0) {
        throw std::invalid_argument("Query set is empty");
    }
    if (out_cap < m) {
        throw std::invalid_argument("Output buffer is too small: capacity " +
                                    std::to_string(out_cap) + ", required " + std::to_string(m));
    }
    if (mode != static_cast<int>(InterpolationMode::Linear) &&
        mode != static_cast<int>(InterpolationMode::Lagrange)) {
        throw std::invalid_argument("Unknown interpolation mode: " + std::to_string(mode));
    }

    // Prepare: усі значення обчислюються у тимчасовому буфері.
    std::vector<double> temp(m);
    for (std::size_t i = 0; i < m; ++i) {
        temp[i] = (mode == static_cast<int>(InterpolationMode::Linear))
                      ? linearInterpolation(xs, ys, n, query_xs[i])
                      : lagrange(xs, ys, n, query_xs[i]);
    }
    // Commit: копіювання double не генерує винятків.
    std::copy(temp.begin(), temp.end(), out_ys);
    return m;
}

double interpolationError(double exact_y, double approx_y) {
    if (!std::isfinite(exact_y) || !std::isfinite(approx_y)) {
        throw std::domain_error("interpolationError: arguments must be finite");
    }
    return std::fabs(exact_y - approx_y);
}

} // namespace interp
