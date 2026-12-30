// O mínimo para testar sem dependências.
#pragma once
#include <cstdio>
#include <iostream>
#include <string>

inline int g_failures = 0, g_checks = 0;

#define CHECK(condition)                                                          \
    do {                                                                          \
        g_checks++;                                                               \
        if (!(condition)) {                                                       \
            g_failures++;                                                         \
            std::cout << __FILE__ << ":" << __LINE__ << ": " << #condition << "\n"; \
        }                                                                         \
    } while (0)

#define CHECK_EQ(actual, expected)                                                            \
    do {                                                                                      \
        g_checks++;                                                                           \
        const auto got_ = (actual);                                                           \
        const decltype(got_) want_ = (expected);                                              \
        if (!(got_ == want_)) {                                                               \
            g_failures++;                                                                     \
            std::cout << __FILE__ << ":" << __LINE__ << ": " << #actual << " = " << got_      \
                      << ", esperado " << want_ << "\n";                                      \
        }                                                                                     \
    } while (0)

inline int finish(const char* name) {
    std::cout << name << ": " << g_checks - g_failures << " de " << g_checks << " verificações passaram\n";
    return g_failures ? 1 : 0;
}
