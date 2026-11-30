#pragma once
// Бібліотека інтерполяції (ЛР №4), модернізована в ЛР №7:
// замість повернення NaN / кодів помилок функції генерують винятки
// (див. InterpolationExceptions.h).

#include <cstddef>
#include <vector>

#include "InterpolationExceptions.h"

namespace interp {

// Режим інтерполяції.
//   Linear   - кусково-лінійна інтерполяція, екстраполяцію НЕ підтримує;
//   Lagrange - поліном Лагранжа, екстраполяцію підтримує.
enum class InterpolationMode : int { Linear = 0, Lagrange = 1 };

// Обмеження обчислювальних ресурсів.
inline constexpr std::size_t kMaxLagrangeNodes = 50;   // поліном Лагранжа степеня <= 49
inline constexpr std::size_t kMinLinearNodes = 2;      // для відрізка потрібні два вузли
inline constexpr std::size_t kMaxNodesTotal = 100000;  // загальне обмеження набору
inline constexpr double kDuplicateEps = 1e-12;         // поріг рівності абсцис

// Перевіряє набір вузлів (нижній рівень ланцюжка викликів).
// Генерує:
//   std::invalid_argument        - nullptr або n == 0 (порожній набір);
//   NodeCountException           - n > kMaxNodesTotal;
//   InvalidNodeValueException    - xs[i] або ys[i] є NaN/Inf;
//   DuplicateAbscissaException   - дві абсциси збігаються.
void validateNodes(const double* xs, const double* ys, std::size_t n);

// Перевіряє точку запиту: NaN/Inf -> std::domain_error.
void validateQueryPoint(double x);

// Поліном Лагранжа у точці x (екстраполяцію дозволено).
// Додатково: n > kMaxLagrangeNodes -> NodeCountException;
//            нескінченний результат -> std::overflow_error.
double lagrange(const double* xs, const double* ys, std::size_t n, double x);

// Кусково-лінійна інтерполяція у точці x; xs повинні строго зростати.
// Додатково: n < 2 -> NodeCountException;
//            xs не зростають -> std::invalid_argument;
//            x поза [xs[0], xs[n-1]] -> std::out_of_range (екстраполяція не підтримується);
//            нескінченний результат -> std::overflow_error.
double linearInterpolation(const double* xs, const double* ys, std::size_t n, double x);

// Пакетна інтерполяція для m точок query_xs у буфер out_ys місткості out_cap.
// mode: 0 - лінійна, 1 - Лагранж; інше значення -> std::invalid_argument.
// out_cap < m -> std::invalid_argument.
// Гарантія: STRONG щодо out_ys - результати обчислюються у тимчасовому буфері
// і копіюються в out_ys лише після успіху для всіх точок.
// Повертає кількість обчислених значень (m).
std::size_t interpolate(const double* xs, const double* ys, std::size_t n,
                        const double* query_xs, std::size_t m,
                        double* out_ys, std::size_t out_cap, int mode);

// Абсолютна похибка |approx_y - exact_y|; NaN/Inf -> std::domain_error.
double interpolationError(double exact_y, double approx_y);

} // namespace interp
