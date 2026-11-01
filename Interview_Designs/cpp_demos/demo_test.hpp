#pragma once

#include <cstdlib>
#include <iostream>

// Unlike assert, this check still evaluates its expression in Release builds.
inline void checkDemo(bool condition, const char* expression, const char* file, int line) {
    if (!condition) {
        std::cerr << file << ':' << line << ": check failed: " << expression << '\n';
        std::exit(EXIT_FAILURE);
    }
}

// Reports a failed demo expectation with its source expression and location.
#define CHECK(...) checkDemo(static_cast<bool>((__VA_ARGS__)), #__VA_ARGS__, __FILE__, __LINE__)