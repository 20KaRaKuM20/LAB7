// Демонстраційна програма ЛР №7 (варіант 3 - інтерполяція).
// Вивід англійською, щоб уникнути проблем із кодуванням консолі Windows.

#include <exception>
#include <iomanip>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <vector>

#include "Interpolation.h"
#include "InterpolationExceptions.h"
#include "InterpolationTask.h"
#include "ScopeLogger.h"

using namespace interp;

namespace {

const double kInf = std::numeric_limits<double>::infinity();
const double kNaN = std::numeric_limits<double>::quiet_NaN();

void printTask(const InterpolationTask& task) {
    std::cout << "  nodes (" << task.size() << "):";
    for (std::size_t i = 0; i < task.size(); ++i) {
        std::cout << " (" << task.xs()[i] << ", " << task.ys()[i] << ")";
    }
    std::cout << '\n';
}

// Єдиний обробник для сценаріїв: від найбільш спеціалізованого типу до загального.
template <typename Action>
void runScenario(const char* title, Action action) {
    std::cout << "\n--- " << title << " ---\n";
    try {
        action();
        std::cout << "  OK (no exception)\n";
    } catch (const InvalidNodeValueException& e) {
        std::cout << "  [InvalidNodeValueException] " << e.what() << "\n"
                  << "    parameter=" << e.parameter() << " index=" << e.index()
                  << " value=" << e.value() << '\n';
    } catch (const DuplicateAbscissaException& e) {
        std::cout << "  [DuplicateAbscissaException] " << e.what() << "\n"
                  << "    indices=" << e.firstIndex() << "," << e.secondIndex()
                  << " x=" << e.value() << '\n';
    } catch (const NodeCountException& e) {
        std::cout << "  [NodeCountException] " << e.what() << "\n"
                  << "    actual=" << e.actual() << " allowed=[" << e.minAllowed() << ", "
                  << e.maxAllowed() << "]\n";
    } catch (const InterpolationException& e) {
        std::cout << "  [InterpolationException] " << e.what() << '\n';
    } catch (const std::out_of_range& e) {
        std::cout << "  [std::out_of_range] " << e.what() << '\n';
    } catch (const std::invalid_argument& e) {
        std::cout << "  [std::invalid_argument] " << e.what() << '\n';
    } catch (const std::domain_error& e) {
        std::cout << "  [std::domain_error] " << e.what() << '\n';
    } catch (const std::overflow_error& e) {
        std::cout << "  [std::overflow_error] " << e.what() << '\n';
    } catch (const std::exception& e) {
        std::cout << "  [std::exception] " << e.what() << '\n';
    }
}

// ---------- Ланцюжок із трьох функцій для дослідження розкручування стека ----------

// Рівень 3: виникнення винятку (лінійна інтерполяція поза межами вузлів).
double level3_evaluate(const InterpolationTask& task, double x) {
    ScopeLogger logger("level3_evaluate");
    std::cout << "  level3: evaluating linear interpolation at x = " << x << '\n';
    double value = task.evaluate(x, InterpolationMode::Linear); // кидає std::out_of_range
    std::cout << "  level3: this line is never reached\n";
    return value;
}

// Рівень 2: перехоплення, діагностика та повторне генерування через throw;
double level2_process(const InterpolationTask& task, double x) {
    ScopeLogger logger("level2_process");
    try {
        ScopeLogger inner("level2_try_block");
        return level3_evaluate(task, x);
    } catch (const std::exception& e) {
        std::cout << "  [LOG level2] caught: " << e.what() << '\n'
                  << "  [LOG level2] nodes range = [" << task.minX() << ", " << task.maxX()
                  << "], rethrowing...\n";
        throw; // повторне генерування того самого об'єкта винятку (без slicing)
    }
}

// Рівень 1: проміжна функція без обробника.
double level1_report(const InterpolationTask& task, double x) {
    ScopeLogger logger("level1_report");
    double y = level2_process(task, x);
    std::cout << "  level1: result = " << y << '\n';
    return y;
}

} // namespace

int main() {
    std::cout << std::setprecision(10);
    std::cout << "=== 1. Normal operation ===\n";
    // Вузли для f(x) = x^2
    InterpolationTask task({0.0, 1.0, 2.0, 3.0}, {0.0, 1.0, 4.0, 9.0});
    printTask(task);
    const double x = 1.5;
    const double exact = x * x;
    const double yLagr = task.evaluate(x, InterpolationMode::Lagrange);
    const double yLin = task.evaluate(x, InterpolationMode::Linear);
    std::cout << "  x = " << x << " exact = " << exact << '\n'
              << "  Lagrange = " << yLagr << " error = " << interpolationError(exact, yLagr) << '\n'
              << "  Linear   = " << yLin << " error = " << interpolationError(exact, yLin) << '\n';
    const auto batch = task.evaluateMany({0.5, 1.5, 2.5}, InterpolationMode::Lagrange);
    std::cout << "  batch Lagrange:";
    for (double v : batch) std::cout << ' ' << v;
    std::cout << '\n';

    std::cout << "\n=== 2. Error scenarios ===\n";
    runScenario("1) empty node set", [] { InterpolationTask t({}, {}); });
    runScenario("2) duplicate abscissas", [] { InterpolationTask t({0, 1, 1, 2}, {0, 1, 2, 3}); });
    runScenario("3) NaN in node ys", [] { InterpolationTask t({0, 1, 2}, {0, kNaN, 4}); });
    runScenario("3b) Inf in node xs", [] { InterpolationTask t({0, kInf, 2}, {0, 1, 4}); });
    runScenario("4) extrapolation with linear mode",
                [&task] { (void)task.evaluate(10.0, InterpolationMode::Linear); });
    runScenario("5) invalid node count (1 node)", [] { InterpolationTask t({1.0}, {2.0}); });
    runScenario("5b) xs/ys size mismatch", [] { InterpolationTask t({0, 1, 2}, {0, 1}); });
    runScenario("6) NaN query point",
                [&task] { (void)task.evaluate(kNaN, InterpolationMode::Lagrange); });
    runScenario("7) result overflow", [] {
        InterpolationTask t({0.0, 1.0}, {1e308, -1e308});
        (void)t.evaluate(10.0, InterpolationMode::Lagrange);
    });
    runScenario("8) node index out of range", [&task] { (void)task.nodeX(42); });
    runScenario("9) invalid mode in C-style API", [] {
        double xs[] = {0, 1}, ys[] = {0, 1}, q[] = {0.5}, out[1];
        interpolate(xs, ys, 2, q, 1, out, 1, 7);
    });

    std::cout << "\n=== 3. Stack unwinding (3-level call chain) ===\n";
    try {
        ScopeLogger mainLogger("main_try_block");
        level1_report(task, 5.0);
    } catch (const std::out_of_range& e) {
        std::cout << "  [MAIN] caught std::out_of_range: " << e.what() << '\n';
    } catch (const std::exception& e) {
        std::cout << "  [MAIN] caught std::exception: " << e.what() << '\n';
    }
    std::cout << "  Program continues normally.\n";

    std::cout << "\n=== 4. Strong guarantee: replaceNodes ===\n";
    std::cout << "Before:\n";
    printTask(task);
    try {
        // Вузли 0..3 коректні, а 4-й дублює абсцису 1.0 - помилка виявляється на етапі перевірки.
        task.replaceNodes({10, 1, 20, 30, 1}, {1, 2, 3, 4, 5});
    } catch (const DuplicateAbscissaException& e) {
        std::cout << "  [DuplicateAbscissaException] " << e.what() << '\n';
    }
    std::cout << "After failed replaceNodes:\n";
    printTask(task);
    std::cout << "  invariants hold: " << std::boolalpha << task.checkInvariants() << '\n';

    task.replaceNodes({3, 1, 2}, {9, 1, 4});
    std::cout << "After successful replaceNodes (input unsorted, stored sorted):\n";
    printTask(task);

    return 0;
}
