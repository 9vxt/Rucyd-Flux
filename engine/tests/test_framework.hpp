#pragma once

// Minimal dependency-free test framework for RUCYD FLUX.
// Supports self-registering tests and clear failure messages.

#include <cmath>
#include <exception>
#include <functional>
#include <iostream>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

namespace fluxtest {

struct Failure : std::exception {
    explicit Failure(std::string text) : message(std::move(text)) {}
    const char* what() const noexcept override { return message.c_str(); }
    std::string message;
};

struct TestCase {
    std::string name;
    std::function<void()> body;
};

inline std::vector<TestCase>& registry() {
    static std::vector<TestCase> tests;
    return tests;
}

struct Registrar {
    Registrar(std::string name, std::function<void()> body) {
        registry().push_back({std::move(name), std::move(body)});
    }
};

inline std::string location(const char* file, int line) {
    return std::string(file) + ":" + std::to_string(line);
}

template <typename A, typename B>
std::string describe(const char* exprA, const A& a, const char* exprB, const B& b) {
    std::ostringstream out;
    out << exprA << " = (" << a << "), " << exprB << " = (" << b << ")";
    return out.str();
}

inline int runAll() {
    int passed = 0;
    int failed = 0;
    std::cout << "Running " << registry().size() << " test(s)\n";
    for (const TestCase& test : registry()) {
        try {
            test.body();
            ++passed;
            std::cout << "[PASS] " << test.name << "\n";
        } catch (const std::exception& error) {
            ++failed;
            std::cout << "[FAIL] " << test.name << ": " << error.what() << "\n";
        } catch (...) {
            ++failed;
            std::cout << "[FAIL] " << test.name << ": unknown exception\n";
        }
    }
    std::cout << "\n" << passed << " passed, " << failed << " failed, "
              << (passed + failed) << " total\n";
    return failed == 0 ? 0 : 1;
}

}  // namespace fluxtest

#define FLUX_TEST(name)                                                        \
    static void name();                                                        \
    static ::fluxtest::Registrar flux_registrar_##name(#name, name);           \
    static void name()

#define REQUIRE(condition)                                                     \
    do {                                                                       \
        if (!(condition)) {                                                    \
            throw ::fluxtest::Failure(                                         \
                ::fluxtest::location(__FILE__, __LINE__) +                     \
                ": REQUIRE failed: " #condition);                              \
        }                                                                      \
    } while (false)

#define REQUIRE_EQ(actual, expected)                                           \
    do {                                                                       \
        const auto& flux_a = (actual);                                         \
        const auto& flux_b = (expected);                                       \
        if (!(flux_a == flux_b)) {                                             \
            throw ::fluxtest::Failure(                                         \
                ::fluxtest::location(__FILE__, __LINE__) +                     \
                ": REQUIRE_EQ failed: " +                                      \
                ::fluxtest::describe(#actual, flux_a, #expected, flux_b));     \
        }                                                                      \
    } while (false)

#define REQUIRE_NEAR(actual, expected, tolerance)                              \
    do {                                                                       \
        const auto flux_a = (actual);                                          \
        const auto flux_b = (expected);                                        \
        if (!(std::fabs(flux_a - flux_b) <= (tolerance))) {                    \
            throw ::fluxtest::Failure(                                         \
                ::fluxtest::location(__FILE__, __LINE__) +                     \
                ": REQUIRE_NEAR failed: " +                                    \
                ::fluxtest::describe(#actual, flux_a, #expected, flux_b));     \
        }                                                                      \
    } while (false)

#define REQUIRE_THROWS(expression, exceptionType)                              \
    do {                                                                       \
        bool flux_threw = false;                                               \
        try {                                                                  \
            (void)(expression);                                                \
        } catch (const exceptionType&) {                                       \
            flux_threw = true;                                                 \
        } catch (...) {                                                        \
        }                                                                      \
        if (!flux_threw) {                                                     \
            throw ::fluxtest::Failure(                                         \
                ::fluxtest::location(__FILE__, __LINE__) +                     \
                ": expected " #exceptionType " from: " #expression);           \
        }                                                                      \
    } while (false)
