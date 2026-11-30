#pragma once
// RAII-клас для дослідження розкручування стека:
// конструктор повідомляє про вхід в область видимості, деструктор - про вихід.

#include <iostream>
#include <ostream>
#include <string>
#include <utility>

namespace interp {

class ScopeLogger {
public:
    explicit ScopeLogger(std::string name, std::ostream& out = std::cout)
        : name_(std::move(name)), out_(&out) {
        *out_ << "[ENTER] " << name_ << '\n';
    }

    // Деструктор не випускає винятків назовні (виклик під час розкручування стека
    // з винятком, що вилітає, призвів би до std::terminate()).
    ~ScopeLogger() noexcept {
        try {
            *out_ << "[EXIT ] " << name_ << '\n';
        } catch (...) {
            // помилку журналювання свідомо поглинаємо
        }
    }

    ScopeLogger(const ScopeLogger&) = delete;
    ScopeLogger& operator=(const ScopeLogger&) = delete;

private:
    std::string name_;
    std::ostream* out_;
};

} // namespace interp
