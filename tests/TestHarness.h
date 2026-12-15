#pragma once

// A deliberately tiny test harness: no dependency to fetch, runs anywhere CMake runs.

#include <cstdio>
#include <functional>
#include <string>
#include <string_view>
#include <vector>

namespace testing {

struct TestCase {
    const char* name;
    std::function<void()> body;
};

inline std::vector<TestCase>& registry() {
    static std::vector<TestCase> tests;
    return tests;
}

inline int& failures() {
    static int count = 0;
    return count;
}

struct Registrar {
    Registrar(const char* name, std::function<void()> body) { registry().push_back({name, std::move(body)}); }
};

inline void fail(const char* file, int line, const std::string& what) {
    ++failures();
    std::printf("    %s:%d: %s\n", file, line, what.c_str());
}

inline std::string quoted(std::string_view text) { return "\"" + std::string(text) + "\""; }

}  // namespace testing

#define TEST_CONCAT_INNER(a, b) a##b
#define TEST_CONCAT(a, b) TEST_CONCAT_INNER(a, b)

#define TEST(name)                                                                               \
    static void name();                                                                          \
    static const ::testing::Registrar TEST_CONCAT(registrar_, name)(#name, name);               \
    static void name()

#define EXPECT_TRUE(condition)                                                                   \
    do {                                                                                         \
        if (!(condition)) ::testing::fail(__FILE__, __LINE__, "expected true: " #condition);     \
    } while (0)

#define EXPECT_EQ(expected, actual)                                                              \
    do {                                                                                         \
        const auto& expectedValue_ = (expected);                                                 \
        const auto& actualValue_ = (actual);                                                     \
        if (!(expectedValue_ == actualValue_))                                                   \
            ::testing::fail(__FILE__, __LINE__, "expected " #expected " == " #actual);           \
    } while (0)

#define EXPECT_STR_EQ(expected, actual)                                                          \
    do {                                                                                         \
        const std::string expectedValue_{std::string_view(expected)};                                      \
        const std::string actualValue_{std::string_view(actual)};                                        \
        if (expectedValue_ != actualValue_)                                                      \
            ::testing::fail(__FILE__, __LINE__,                                                  \
                            "expected " + ::testing::quoted(expectedValue_) + "\n      actual   " + \
                                ::testing::quoted(actualValue_));                                \
    } while (0)
