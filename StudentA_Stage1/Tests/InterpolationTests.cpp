// Модульні тести Google Test для бібліотеки інтерполяції (ЛР №7, варіант 3).

#include <gtest/gtest.h>

#include <cmath>
#include <limits>
#include <sstream>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <vector>

#include "Interpolation.h"
#include "InterpolationExceptions.h"
#include "InterpolationTask.h"
#include "ScopeLogger.h"

using namespace interp;

namespace {

const double kInf = std::numeric_limits<double>::infinity();
const double kNaN = std::numeric_limits<double>::quiet_NaN();

// Вузли для f(x) = x^2 на [0, 3].
InterpolationTask makeSquareTask() {
    return InterpolationTask({0.0, 1.0, 2.0, 3.0}, {0.0, 1.0, 4.0, 9.0});
}

// Повний знімок стану для перевірки сильної гарантії.
struct Snapshot {
    std::vector<double> xs;
    std::vector<double> ys;
    explicit Snapshot(const InterpolationTask& t) : xs(t.xs()), ys(t.ys()) {}
};

void expectUnchanged(const InterpolationTask& t, const Snapshot& s) {
    ASSERT_EQ(t.size(), s.xs.size());
    for (std::size_t i = 0; i < s.xs.size(); ++i) {
        EXPECT_DOUBLE_EQ(t.xs()[i], s.xs[i]) << "x at index " << i;
        EXPECT_DOUBLE_EQ(t.ys()[i], s.ys[i]) << "y at index " << i;
    }
    EXPECT_TRUE(t.checkInvariants());
}

std::vector<double> range(std::size_t n) {
    std::vector<double> v(n);
    for (std::size_t i = 0; i < n; ++i) v[i] = static_cast<double>(i);
    return v;
}

} // namespace

// =====================================================================
// 1. Коректне виконання основних операцій
// =====================================================================

TEST(LibraryFunctions, LagrangeReproducesQuadraticExactly) {
    const double xs[] = {0.0, 1.0, 2.0, 3.0};
    const double ys[] = {0.0, 1.0, 4.0, 9.0};
    EXPECT_NEAR(lagrange(xs, ys, 4, 1.5), 2.25, 1e-12);
    EXPECT_NEAR(lagrange(xs, ys, 4, 2.5), 6.25, 1e-12);
}

TEST(LibraryFunctions, LagrangeSupportsExtrapolation) {
    const double xs[] = {0.0, 1.0, 2.0};
    const double ys[] = {0.0, 1.0, 4.0};
    EXPECT_NEAR(lagrange(xs, ys, 3, 5.0), 25.0, 1e-9);
    EXPECT_NEAR(lagrange(xs, ys, 3, -2.0), 4.0, 1e-9);
}

TEST(LibraryFunctions, LagrangeSingleNodeIsConstant) {
    const double xs[] = {2.0};
    const double ys[] = {7.0};
    EXPECT_DOUBLE_EQ(lagrange(xs, ys, 1, 100.0), 7.0);
}

TEST(LibraryFunctions, LinearInterpolationBetweenNodes) {
    const double xs[] = {0.0, 1.0, 2.0, 3.0};
    const double ys[] = {0.0, 1.0, 4.0, 9.0};
    EXPECT_NEAR(linearInterpolation(xs, ys, 4, 1.5), 2.5, 1e-12);
    EXPECT_NEAR(linearInterpolation(xs, ys, 4, 0.25), 0.25, 1e-12);
    EXPECT_NEAR(linearInterpolation(xs, ys, 4, 2.9), 8.5, 1e-12);
}

TEST(LibraryFunctions, LinearInterpolationOfSineHasSmallError) {
    std::vector<double> xs, ys;
    for (int i = 0; i <= 100; ++i) {
        xs.push_back(i * 0.01 * 3.141592653589793);
        ys.push_back(std::sin(xs.back()));
    }
    const double x = 1.0;
    const double approx = linearInterpolation(xs.data(), ys.data(), xs.size(), x);
    // h = pi/100, похибка лінійної інтерполяції <= h^2/8 * max|f''| ~ 1.2e-4
    EXPECT_NEAR(approx, std::sin(x), 1.3e-4);
}

TEST(LibraryFunctions, BatchInterpolateFillsOutput) {
    const double xs[] = {0.0, 1.0, 2.0, 3.0};
    const double ys[] = {0.0, 1.0, 4.0, 9.0};
    const double q[] = {0.5, 1.5, 2.5};
    double out[3] = {};
    EXPECT_EQ(interpolate(xs, ys, 4, q, 3, out, 3, 1), 3u);
    EXPECT_NEAR(out[0], 0.25, 1e-12);
    EXPECT_NEAR(out[1], 2.25, 1e-12);
    EXPECT_NEAR(out[2], 6.25, 1e-12);
}

TEST(LibraryFunctions, InterpolationErrorIsAbsoluteDifference) {
    EXPECT_NEAR(interpolationError(2.25, 2.5), 0.25, 1e-15);
    EXPECT_NEAR(interpolationError(-1.0, 1.0), 2.0, 1e-15);
    EXPECT_DOUBLE_EQ(interpolationError(3.0, 3.0), 0.0);
}

TEST(InterpolationTaskTest, ConstructorSortsNodesByX) {
    InterpolationTask t({3.0, 1.0, 2.0, 0.0}, {9.0, 1.0, 4.0, 0.0});
    ASSERT_EQ(t.size(), 4u);
    EXPECT_EQ(t.xs(), (std::vector<double>{0.0, 1.0, 2.0, 3.0}));
    EXPECT_EQ(t.ys(), (std::vector<double>{0.0, 1.0, 4.0, 9.0}));
    EXPECT_DOUBLE_EQ(t.minX(), 0.0);
    EXPECT_DOUBLE_EQ(t.maxX(), 3.0);
}

TEST(InterpolationTaskTest, EvaluateBothModes) {
    const auto t = makeSquareTask();
    EXPECT_NEAR(t.evaluate(1.5, InterpolationMode::Lagrange), 2.25, 1e-12);
    EXPECT_NEAR(t.evaluate(1.5, InterpolationMode::Linear), 2.5, 1e-12);
    const auto v = t.evaluateMany({0.5, 2.5}, InterpolationMode::Lagrange);
    ASSERT_EQ(v.size(), 2u);
    EXPECT_NEAR(v[0], 0.25, 1e-12);
    EXPECT_NEAR(v[1], 6.25, 1e-12);
}

TEST(InterpolationTaskTest, ModifiersWorkOnSuccess) {
    auto t = makeSquareTask();
    t.addNode(1.5, 2.25);
    ASSERT_EQ(t.size(), 5u);
    EXPECT_DOUBLE_EQ(t.nodeX(2), 1.5);
    EXPECT_DOUBLE_EQ(t.nodeY(2), 2.25);

    t.setNodeValue(0, -1.0);
    EXPECT_DOUBLE_EQ(t.nodeY(0), -1.0);

    t.removeNode(0);
    ASSERT_EQ(t.size(), 4u);
    EXPECT_DOUBLE_EQ(t.minX(), 1.0);

    t.replaceNodes({5.0, 4.0}, {25.0, 16.0});
    EXPECT_EQ(t.xs(), (std::vector<double>{4.0, 5.0}));
    EXPECT_EQ(t.ys(), (std::vector<double>{16.0, 25.0}));
    EXPECT_TRUE(t.checkInvariants());
}

// =====================================================================
// 2. Сценарії помилок: тип винятку
// =====================================================================

// Сценарій 1: порожній набір вузлів -> std::invalid_argument
TEST(ErrorScenarios, EmptyNodeSet) {
    EXPECT_THROW(InterpolationTask({}, {}), std::invalid_argument);
    const double xs[] = {0.0};
    EXPECT_THROW(lagrange(xs, xs, 0, 0.0), std::invalid_argument);
    EXPECT_THROW(lagrange(nullptr, xs, 1, 0.0), std::invalid_argument);
}

// Сценарій 2: дублікати абсцис -> DuplicateAbscissaException
TEST(ErrorScenarios, DuplicateAbscissas) {
    EXPECT_THROW(InterpolationTask({0, 1, 1, 2}, {0, 1, 2, 3}), DuplicateAbscissaException);
    const double xs[] = {0.0, 2.0, 0.0};
    const double ys[] = {1.0, 2.0, 3.0};
    EXPECT_THROW(lagrange(xs, ys, 3, 1.0), DuplicateAbscissaException);
    // похідний клас перехоплюється і як базовий
    EXPECT_THROW(lagrange(xs, ys, 3, 1.0), InterpolationException);
    EXPECT_THROW(lagrange(xs, ys, 3, 1.0), std::runtime_error);
}

// Сценарій 3: NaN/Inf у вузлах -> InvalidNodeValueException
TEST(ErrorScenarios, NonFiniteNodeValues) {
    EXPECT_THROW(InterpolationTask({0, kNaN}, {0, 1}), InvalidNodeValueException);
    EXPECT_THROW(InterpolationTask({0, 1}, {kInf, 1}), InvalidNodeValueException);
    EXPECT_THROW(InterpolationTask({0, 1}, {0, -kInf}), InvalidNodeValueException);
}

// Сценарій 4: вихід за інтервал для операції без екстраполяції -> std::out_of_range
TEST(ErrorScenarios, ExtrapolationNotSupportedByLinear) {
    const auto t = makeSquareTask();
    EXPECT_THROW((void)t.evaluate(-0.001, InterpolationMode::Linear), std::out_of_range);
    EXPECT_THROW((void)t.evaluate(3.001, InterpolationMode::Linear), std::out_of_range);
    // Лагранж підтримує екстраполяцію - винятку немає
    EXPECT_NO_THROW((void)t.evaluate(3.001, InterpolationMode::Lagrange));
}

// Сценарій 5: некоректна кількість вузлів -> NodeCountException
TEST(ErrorScenarios, InvalidNodeCount) {
    EXPECT_THROW(InterpolationTask({1.0}, {2.0}), NodeCountException);
    const double xs[] = {1.0};
    const double ys[] = {2.0};
    EXPECT_THROW(linearInterpolation(xs, ys, 1, 1.0), NodeCountException);
}

// Сценарій 6: точка запиту NaN/Inf -> std::domain_error
TEST(ErrorScenarios, NonFiniteQueryPoint) {
    const auto t = makeSquareTask();
    EXPECT_THROW((void)t.evaluate(kNaN, InterpolationMode::Lagrange), std::domain_error);
    EXPECT_THROW((void)t.evaluate(kInf, InterpolationMode::Linear), std::domain_error);
    EXPECT_THROW(interpolationError(kNaN, 1.0), std::domain_error);
}

// Сценарій 7: переповнення результату -> std::overflow_error
TEST(ErrorScenarios, ResultOverflow) {
    InterpolationTask t({0.0, 1.0}, {1e308, -1e308});
    EXPECT_THROW((void)t.evaluate(10.0, InterpolationMode::Lagrange), std::overflow_error);
}

// Сценарій 8: некоректний індекс вузла -> std::out_of_range
TEST(ErrorScenarios, NodeIndexOutOfRange) {
    auto t = makeSquareTask();
    EXPECT_THROW((void)t.nodeX(4), std::out_of_range);
    EXPECT_THROW((void)t.nodeY(100), std::out_of_range);
    EXPECT_THROW(t.setNodeValue(4, 1.0), std::out_of_range);
    EXPECT_THROW(t.removeNode(4), std::out_of_range);
}

// Сценарій 9: невідповідні аргументи C-API -> std::invalid_argument
TEST(ErrorScenarios, InvalidArgumentsInBatchApi) {
    const double xs[] = {0.0, 1.0};
    const double ys[] = {0.0, 1.0};
    const double q[] = {0.5, 0.7};
    double out[2] = {};
    EXPECT_THROW(interpolate(xs, ys, 2, q, 2, out, 2, 7), std::invalid_argument);   // режим
    EXPECT_THROW(interpolate(xs, ys, 2, q, 2, out, 1, 0), std::invalid_argument);   // буфер
    EXPECT_THROW(interpolate(xs, ys, 2, q, 0, out, 2, 0), std::invalid_argument);   // m == 0
    EXPECT_THROW(InterpolationTask({0, 1, 2}, {0, 1}), std::invalid_argument);      // розміри
    const double unsorted[] = {2.0, 0.0, 1.0};
    EXPECT_THROW(linearInterpolation(unsorted, unsorted, 3, 1.0), std::invalid_argument);
}

// =====================================================================
// 3. Діагностичні дані користувацьких винятків
// =====================================================================

TEST(ExceptionDiagnostics, InvalidNodeValueCarriesParameterIndexValue) {
    try {
        InterpolationTask t({0.0, 1.0, 2.0}, {0.0, 1.0, kInf});
        FAIL() << "exception expected";
    } catch (const InvalidNodeValueException& e) {
        EXPECT_EQ(e.parameter(), "ys");
        EXPECT_EQ(e.index(), 2u);
        EXPECT_TRUE(std::isinf(e.value()));
        EXPECT_NE(std::string(e.what()).find("ys[2]"), std::string::npos);
    }
}

TEST(ExceptionDiagnostics, DuplicateCarriesIndices) {
    try {
        InterpolationTask t({5.0, 1.0, 3.0, 1.0}, {0, 0, 0, 0});
        FAIL() << "exception expected";
    } catch (const DuplicateAbscissaException& e) {
        EXPECT_EQ(e.firstIndex(), 1u);
        EXPECT_EQ(e.secondIndex(), 3u);
        EXPECT_DOUBLE_EQ(e.value(), 1.0);
    }
}

TEST(ExceptionDiagnostics, NodeCountCarriesLimits) {
    try {
        InterpolationTask t({1.0}, {1.0});
        FAIL() << "exception expected";
    } catch (const NodeCountException& e) {
        EXPECT_EQ(e.actual(), 1u);
        EXPECT_EQ(e.minAllowed(), InterpolationTask::kMinNodes);
        EXPECT_EQ(e.maxAllowed(), InterpolationTask::kMaxNodes);
    }
}

// =====================================================================
// 4. Граничні значення
// =====================================================================

TEST(BoundaryValues, LinearAtExactEndpointsAndNodes) {
    const auto t = makeSquareTask();
    EXPECT_DOUBLE_EQ(t.evaluate(0.0, InterpolationMode::Linear), 0.0);
    EXPECT_DOUBLE_EQ(t.evaluate(3.0, InterpolationMode::Linear), 9.0);
    EXPECT_DOUBLE_EQ(t.evaluate(2.0, InterpolationMode::Linear), 4.0);
}

TEST(BoundaryValues, MinimalNodeCountIsAccepted) {
    InterpolationTask t({0.0, 2.0}, {0.0, 4.0});
    EXPECT_EQ(t.size(), InterpolationTask::kMinNodes);
    EXPECT_NEAR(t.evaluate(0.5, InterpolationMode::Linear), 1.0, 1e-12);
}

TEST(BoundaryValues, MaximalNodeCount) {
    const auto xs = range(InterpolationTask::kMaxNodes);
    EXPECT_NO_THROW(InterpolationTask(xs, xs));
    const auto xs2 = range(InterpolationTask::kMaxNodes + 1);
    EXPECT_THROW(InterpolationTask(xs2, xs2), NodeCountException);
}

TEST(BoundaryValues, LagrangeNodeLimit) {
    const auto xs50 = range(kMaxLagrangeNodes);
    InterpolationTask ok(xs50, xs50);
    EXPECT_NEAR(ok.evaluate(10.5, InterpolationMode::Lagrange), 10.5, 1e-6);

    const auto xs51 = range(kMaxLagrangeNodes + 1);
    InterpolationTask tooMany(xs51, xs51);
    EXPECT_THROW((void)tooMany.evaluate(10.5, InterpolationMode::Lagrange), NodeCountException);
    // лінійна інтерполяція для того ж набору доступна
    EXPECT_NEAR(tooMany.evaluate(10.5, InterpolationMode::Linear), 10.5, 1e-12);
}

TEST(BoundaryValues, DuplicateToleranceThreshold) {
    EXPECT_THROW(InterpolationTask({1.0, 1.0 + 1e-13}, {0, 1}), DuplicateAbscissaException);
    EXPECT_NO_THROW(InterpolationTask({1.0, 1.0 + 1e-9}, {0, 1}));
}

TEST(BoundaryValues, LargeButFiniteValuesAreAccepted) {
    const double big = std::numeric_limits<double>::max();
    InterpolationTask t({-1.0, 1.0}, {big, big});
    EXPECT_DOUBLE_EQ(t.evaluate(0.0, InterpolationMode::Linear), big);
}

// =====================================================================
// 5. Інваріанти об'єктів
// =====================================================================

TEST(Invariants, HoldAfterConstructionAndEveryModification) {
    InterpolationTask t({4, 2, 0}, {16, 4, 0});
    EXPECT_TRUE(t.checkInvariants());
    t.addNode(3, 9);
    EXPECT_TRUE(t.checkInvariants());
    t.addNode(-1, 1); // вставка на початок
    EXPECT_TRUE(t.checkInvariants());
    t.setNodeValue(1, 0.5);
    EXPECT_TRUE(t.checkInvariants());
    t.removeNode(4);
    EXPECT_TRUE(t.checkInvariants());
    t.replaceNodes({9, 8, 7}, {1, 2, 3});
    EXPECT_TRUE(t.checkInvariants());
}

TEST(Invariants, CannotRemoveBelowMinimum) {
    InterpolationTask t({0.0, 1.0}, {0.0, 1.0});
    EXPECT_THROW(t.removeNode(0), NodeCountException);
    EXPECT_EQ(t.size(), 2u);
    EXPECT_TRUE(t.checkInvariants());
}

TEST(Invariants, CopyIsIndependent) {
    auto a = makeSquareTask();
    InterpolationTask b = a;
    b.setNodeValue(0, 100.0);
    EXPECT_DOUBLE_EQ(a.nodeY(0), 0.0);
    a = b;
    EXPECT_DOUBLE_EQ(a.nodeY(0), 100.0);
    EXPECT_TRUE(a.checkInvariants());
}

TEST(Invariants, MovedFromObjectStaysValid) {
    auto a = makeSquareTask();
    InterpolationTask b = std::move(a); // переміщення виконується як копіювання
    EXPECT_TRUE(a.checkInvariants());   // NOLINT(bugprone-use-after-move)
    EXPECT_TRUE(b.checkInvariants());
}

TEST(Invariants, NoexceptSpecifications) {
    auto t = makeSquareTask();
    static_assert(noexcept(t.size()));
    static_assert(noexcept(t.minX()));
    static_assert(noexcept(t.swap(t)));
    static_assert(noexcept(t.checkInvariants()));
    static_assert(std::is_nothrow_destructible_v<InterpolationTask>);
    static_assert(std::is_nothrow_destructible_v<ScopeLogger>);
    SUCCEED();
}

// =====================================================================
// 6. Сильна гарантія безпеки: після невдалої операції стан не змінюється
// =====================================================================

TEST(StrongGuarantee, ReplaceNodesWithDuplicateKeepsState) {
    auto t = makeSquareTask();
    const Snapshot before(t);
    EXPECT_THROW(t.replaceNodes({10, 1, 20, 30, 1}, {1, 2, 3, 4, 5}), DuplicateAbscissaException);
    expectUnchanged(t, before);
}

TEST(StrongGuarantee, ReplaceNodesWithNaNKeepsState) {
    auto t = makeSquareTask();
    const Snapshot before(t);
    EXPECT_THROW(t.replaceNodes({5, 6, 7}, {1, kNaN, 3}), InvalidNodeValueException);
    expectUnchanged(t, before);
}

TEST(StrongGuarantee, ReplaceNodesWithBadCountOrSizesKeepsState) {
    auto t = makeSquareTask();
    const Snapshot before(t);
    EXPECT_THROW(t.replaceNodes({}, {}), std::invalid_argument);
    expectUnchanged(t, before);
    EXPECT_THROW(t.replaceNodes({1}, {1}), NodeCountException);
    expectUnchanged(t, before);
    EXPECT_THROW(t.replaceNodes({1, 2, 3}, {1, 2}), std::invalid_argument);
    expectUnchanged(t, before);
}

TEST(StrongGuarantee, AddNodeFailureKeepsState) {
    auto t = makeSquareTask();
    const Snapshot before(t);
    EXPECT_THROW(t.addNode(2.0, 5.0), DuplicateAbscissaException);
    expectUnchanged(t, before);
    EXPECT_THROW(t.addNode(kNaN, 5.0), InvalidNodeValueException);
    expectUnchanged(t, before);
    EXPECT_THROW(t.addNode(5.0, kInf), InvalidNodeValueException);
    expectUnchanged(t, before);
}

TEST(StrongGuarantee, AddNodeOverCapacityKeepsState) {
    const auto xs = range(InterpolationTask::kMaxNodes);
    InterpolationTask t(xs, xs);
    const Snapshot before(t);
    EXPECT_THROW(t.addNode(-1.0, 0.0), NodeCountException);
    expectUnchanged(t, before);
}

TEST(StrongGuarantee, SetNodeValueFailureKeepsState) {
    auto t = makeSquareTask();
    const Snapshot before(t);
    EXPECT_THROW(t.setNodeValue(1, kNaN), InvalidNodeValueException);
    expectUnchanged(t, before);
}

TEST(StrongGuarantee, BatchInterpolateKeepsOutputBufferOnFailure) {
    const double xs[] = {0.0, 1.0, 2.0};
    const double ys[] = {0.0, 1.0, 4.0};
    const double q[] = {0.5, 1.5, 5.0}; // третя точка - поза інтервалом
    double out[3] = {-7.0, -7.0, -7.0};
    EXPECT_THROW(interpolate(xs, ys, 3, q, 3, out, 3, 0), std::out_of_range);
    for (double v : out) EXPECT_DOUBLE_EQ(v, -7.0);
}

// =====================================================================
// 7. Розкручування стека: порядок деструкторів ScopeLogger
// =====================================================================

namespace {
void unwindLevel3(std::ostream& log, const InterpolationTask& t) {
    ScopeLogger l("L3", log);
    (void)t.evaluate(100.0, InterpolationMode::Linear);
}
void unwindLevel2(std::ostream& log, const InterpolationTask& t) {
    ScopeLogger l("L2", log);
    try {
        unwindLevel3(log, t);
    } catch (const std::exception&) {
        log << "[RETHROW] L2\n";
        throw;
    }
}
void unwindLevel1(std::ostream& log, const InterpolationTask& t) {
    ScopeLogger l("L1", log);
    unwindLevel2(log, t);
}
} // namespace

TEST(StackUnwinding, DestructorsRunInReverseOrderAndTypeIsPreserved) {
    std::ostringstream log;
    const auto t = makeSquareTask();
    EXPECT_THROW(unwindLevel1(log, t), std::out_of_range); // тип збережено після throw;
    EXPECT_EQ(log.str(),
              "[ENTER] L1\n"
              "[ENTER] L2\n"
              "[ENTER] L3\n"
              "[EXIT ] L3\n"
              "[RETHROW] L2\n"
              "[EXIT ] L2\n"
              "[EXIT ] L1\n");
}
