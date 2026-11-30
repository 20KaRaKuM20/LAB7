#pragma once
// Власна ієрархія винятків бібліотеки інтерполяції (ЛР №7, варіант 3).
//
//   std::runtime_error
//     └── InterpolationException            базовий клас усіх винятків бібліотеки
//           ├── InvalidNodeValueException   NaN/Inf у координаті вузла
//           ├── DuplicateAbscissaException  дві однакові абсциси x
//           └── NodeCountException          недопустима кількість вузлів для операції
//
// Окрім власних, бібліотека використовує стандартні винятки:
//   std::invalid_argument - порожній набір, різні довжини xs/ys, nullptr, невідомий режим,
//                           невпорядковані xs у вільній функції лінійної інтерполяції;
//   std::out_of_range     - вихід за межі [x_min, x_max] для операції без екстраполяції,
//                           некоректний індекс вузла;
//   std::domain_error     - точка запиту x є NaN/Inf;
//   std::overflow_error   - результат обчислення не є скінченним числом (переповнення).

#include <cstddef>
#include <stdexcept>
#include <string>

namespace interp {

class InterpolationException : public std::runtime_error {
public:
    explicit InterpolationException(const std::string& message)
        : std::runtime_error(message) {}
};

// Некоректне (не скінченне) значення координати вузла.
class InvalidNodeValueException : public InterpolationException {
public:
    InvalidNodeValueException(const std::string& parameter, std::size_t index, double value)
        : InterpolationException("Invalid node value: " + parameter + "[" +
                                 std::to_string(index) + "] = " + std::to_string(value) +
                                 " (must be finite)"),
          parameter_(parameter), index_(index), value_(value) {}

    const std::string& parameter() const noexcept { return parameter_; }
    std::size_t index() const noexcept { return index_; }
    double value() const noexcept { return value_; }

private:
    std::string parameter_;
    std::size_t index_;
    double value_;
};

// Дублікати абсцис: xs[firstIndex] == xs[secondIndex].
class DuplicateAbscissaException : public InterpolationException {
public:
    DuplicateAbscissaException(std::size_t firstIndex, std::size_t secondIndex, double value)
        : InterpolationException("Duplicate abscissa x = " + std::to_string(value) +
                                 " at indices " + std::to_string(firstIndex) + " and " +
                                 std::to_string(secondIndex)),
          firstIndex_(firstIndex), secondIndex_(secondIndex), value_(value) {}

    std::size_t firstIndex() const noexcept { return firstIndex_; }
    std::size_t secondIndex() const noexcept { return secondIndex_; }
    double value() const noexcept { return value_; }

private:
    std::size_t firstIndex_;
    std::size_t secondIndex_;
    double value_;
};

// Кількість вузлів не відповідає вимогам операції (менше мінімуму / більше максимуму).
class NodeCountException : public InterpolationException {
public:
    NodeCountException(const std::string& operation, std::size_t actual,
                       std::size_t minAllowed, std::size_t maxAllowed)
        : InterpolationException("Invalid node count for " + operation + ": " +
                                 std::to_string(actual) + " (allowed range [" +
                                 std::to_string(minAllowed) + ", " +
                                 std::to_string(maxAllowed) + "])"),
          operation_(operation), actual_(actual), minAllowed_(minAllowed),
          maxAllowed_(maxAllowed) {}

    const std::string& operation() const noexcept { return operation_; }
    std::size_t actual() const noexcept { return actual_; }
    std::size_t minAllowed() const noexcept { return minAllowed_; }
    std::size_t maxAllowed() const noexcept { return maxAllowed_; }

private:
    std::string operation_;
    std::size_t actual_;
    std::size_t minAllowed_;
    std::size_t maxAllowed_;
};

} // namespace interp
