// Демонстрація некоректних підходів до генерування винятків (ЛР №7, п.5).

#include <exception>
#include <iostream>
#include <stdexcept>
#include <string>

// Антипатерн 1: виняток примітивного типу int.
void throwInt() { throw 42; }

// Антипатерн 2: виняток типу std::string.
void throwString() { throw std::string("Duplicate abscissa in node set"); }

// Рекомендований підхід: стандартний клас із ієрархії std::exception.
void throwStandard() { throw std::invalid_argument("Duplicate abscissa in node set"); }

// Антипатерн 3: throw ex; спричиняє object slicing.
void rethrowBySlicing() {
    try {
        throw std::out_of_range("x is outside the node interval");
    } catch (const std::exception& ex) {
        throw ex; // копія статичного типу std::exception - тип out_of_range втрачено
    }
}

void rethrowCorrectly() {
    try {
        throw std::out_of_range("x is outside the node interval");
    } catch (const std::exception&) {
        throw; // той самий об'єкт винятку
    }
}

// Перехоплення лише через std::exception: int та std::string "пролітають" далі.
template <typename F>
void tryWithStdExceptionOnly(const char* title, F f) {
    std::cout << "=== " << title << " ===\n";
    try {
        try {
            f();
        } catch (const std::exception& ex) {
            std::cout << "  catch (const std::exception&): " << ex.what() << '\n';
            return;
        }
    } catch (...) {
        std::cout << "  catch (const std::exception&) did NOT catch it;\n"
                  << "  catch (...) caught an exception of unknown type (no what(), no data)\n";
    }
}

int main() {
    tryWithStdExceptionOnly("Example 1: throw 42 (int)", throwInt);
    tryWithStdExceptionOnly("Example 2: throw std::string", throwString);
    tryWithStdExceptionOnly("Example 3: throw std::invalid_argument", throwStandard);

    std::cout << "=== Example 4: specific handlers for primitive types ===\n";
    try {
        throwInt();
    } catch (int code) {
        std::cout << "  catch (int): code = " << code << " (meaning is unknown to caller)\n";
    }
    try {
        throwString();
    } catch (const std::string& s) {
        std::cout << "  catch (const std::string&): " << s << '\n';
    }

    std::cout << "=== Example 5: throw ex; (object slicing) ===\n";
    try {
        rethrowBySlicing();
    } catch (const std::out_of_range&) {
        std::cout << "  caught std::out_of_range\n";
    } catch (const std::exception&) {
        std::cout << "  caught only base std::exception - type information lost\n";
    }

    std::cout << "=== Example 6: throw; (correct rethrow) ===\n";
    try {
        rethrowCorrectly();
    } catch (const std::out_of_range& ex) {
        std::cout << "  caught std::out_of_range: " << ex.what() << '\n';
    } catch (const std::exception&) {
        std::cout << "  caught base std::exception\n";
    }
    return 0;
}
