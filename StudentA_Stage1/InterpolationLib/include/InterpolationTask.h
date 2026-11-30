#pragma once
// Клас InterpolationTask - набір вузлів інтерполяції зі станом та інваріантами
// (ЛР №7, варіант 3).
//
// ІНВАРІАНТИ (виконуються для кожного об'єкта, доступного через публічний інтерфейс):
//   I1. xs_.size() == ys_.size();
//   I2. kMinNodes <= size() <= kMaxNodes;
//   I3. усі xs_[i], ys_[i] - скінченні числа (не NaN/Inf);
//   I4. xs_ строго зростають (звідси - відсутність дублікатів абсцис).
//
// Конструктор за замовчуванням відсутній: об'єкт створюється одразу з коректним набором.

#include <cstddef>
#include <vector>

#include "Interpolation.h"
#include "InterpolationExceptions.h"

namespace interp {

class InterpolationTask {
public:
    static constexpr std::size_t kMinNodes = 2;
    static constexpr std::size_t kMaxNodes = 1000;

    // Перевіряє дані, сортує вузли за x. Генерує винятки за будь-якого порушення інваріантів.
    InterpolationTask(const std::vector<double>& xs, const std::vector<double>& ys);

    InterpolationTask(const InterpolationTask&) = default;
    // Гарантія: STRONG (copy-and-swap). Почленне присвоєння за замовчуванням дало б лише
    // basic: якби копіювання ys_ кинуло виняток після зміни xs_, порушився б інваріант I1.
    InterpolationTask& operator=(const InterpolationTask& other);
    // Операції переміщення свідомо не оголошуються: переміщення виконується як копіювання.
    // Інакше об'єкт після std::move мав би порожні вектори, тобто порушені інваріанти I2,
    // а такий стан не повинен бути доступним через публічний інтерфейс.
    ~InterpolationTask() = default;

    // ---- Спостерігачі (не змінюють стан) ----
    std::size_t size() const noexcept;
    double minX() const noexcept;
    double maxX() const noexcept;
    const std::vector<double>& xs() const noexcept;
    const std::vector<double>& ys() const noexcept;
    double nodeX(std::size_t index) const;   // std::out_of_range
    double nodeY(std::size_t index) const;   // std::out_of_range
    bool checkInvariants() const noexcept;   // явна перевірка I1-I4 (для тестів)

    // ---- Обчислення (const, стан не змінюють) ----
    // Linear: x поза [minX, maxX] -> std::out_of_range.
    // Lagrange: size() > kMaxLagrangeNodes -> NodeCountException.
    double evaluate(double x, InterpolationMode mode) const;
    std::vector<double> evaluateMany(const std::vector<double>& queries,
                                     InterpolationMode mode) const;

    // ---- Модифікатори ----
    // Гарантія: STRONG. Багатокрокова операція «перевірити -> підготувати -> зафіксувати»:
    // новий набір повністю перевіряється й сортується в тимчасовому об'єкті,
    // потім фіксується через swap() noexcept (copy-and-swap).
    void replaceNodes(const std::vector<double>& xs, const std::vector<double>& ys);

    // Гарантія: STRONG. Перевірка вузла до зміни, вставка в копію, потім swap().
    void addNode(double x, double y);

    // Гарантія: STRONG. Перевірка індексу та значення до зміни стану;
    // фіксація - присвоєння double (не генерує винятків).
    void setNodeValue(std::size_t index, double y);

    // Гарантія: STRONG. Перевірка індексу та мінімальної кількості до зміни стану.
    void removeNode(std::size_t index);

    // Гарантія: NO-THROW.
    void swap(InterpolationTask& other) noexcept;

#ifdef INTERP_INJECT_FAULT
    // Навмисно некоректна реалізація для негативного самоконтролю (див. README).
    static constexpr bool kFaultInjected = true;
#else
    static constexpr bool kFaultInjected = false;
#endif

private:
    std::vector<double> xs_;
    std::vector<double> ys_;
};

// Гарантія: NO-THROW.
inline void swap(InterpolationTask& a, InterpolationTask& b) noexcept { a.swap(b); }

} // namespace interp
