# ЛР №7 — Обробка винятків. Тестування програми (варіант 3, інтерполяція)

Бібліотека `InterpolationStatic` з ЛР №4, доповнена винятками, класом `InterpolationTask`,
RAII (`ScopeLogger`) і тестами Google Test. Цілі: `AppStudentA` (демо), `AntipatternDemo`, `InterpolationTests`.

## Збирання

Visual Studio: пресет `x64 Debug (vcpkg)` → *Build All* → *Test Explorer → Run All*
(gtest встановлюється через `vcpkg.json`). Або:
```
cmake --preset x64-debug && cmake --build --preset x64-debug && ctest --preset x64-debug
```
ф
## Інваріанти `InterpolationTask`

`xs.size() == ys.size()`, `2 ≤ size() ≤ 1000`, усі значення скінченні, `xs` строго зростають.
Перевіряються до зміни стану; конструктора за замовчуванням і переміщення немає.

## Винятки

`std::runtime_error` → `InterpolationException` → `InvalidNodeValueException`, `DuplicateAbscissaException`, `NodeCountException`.

| Помилка | Виняток |
|---|---|
| порожній набір, різні довжини xs/ys, невідомий режим | `std::invalid_argument` |
| дублікати абсцис | `DuplicateAbscissaException` |
| NaN/Inf у вузлах | `InvalidNodeValueException` |
| x поза інтервалом (лінійна, без екстраполяції), поганий індекс | `std::out_of_range` |
| некоректна кількість вузлів | `NodeCountException` |
| точка запиту NaN/Inf | `std::domain_error` |
| переповнення результату | `std::overflow_error` |

## Гарантії

`replaceNodes`, `addNode`, `setNodeValue`, `removeNode`, `operator=` — **strong** (copy-and-swap:
перевірка в тимчасовому об'єкті, потім `swap() noexcept`). `swap`, гетери, деструктори — **no-throw**.

## Розкручування стека

Ланцюжок `level1_report` → `level2_process` (catch + `throw;`) → `level3_evaluate` (`std::out_of_range`).
Очікувано (записано до запуску): `[ENTER]` main → level1 → level2 → level2_try → level3, потім `[EXIT ]`
у зворотному порядку; `level2_try_block` знищується до `catch`, `main` отримує саме `std::out_of_range`.
Фактичний вивід збігся (`docs/demo_output.txt`).

## Антипатерни

`throw 42` і `throw std::string` не ловляться `catch (const std::exception&)`, лише `catch (...)`;
`throw ex;` зрізає тип, `throw;` — ні. Висновок: кидати лише класи, похідні від `std::exception`.

## Тести

41 тест, усі проходять. Негативний самоконтроль (пресет `x64-debug-fault`, помилка в `replaceNodes`):
3 тести сильної гарантії падають, після вимкнення — знову 41/41. Журнали в `docs/`.
