#include "TestHarness.h"

int main() {
    int failedTests = 0;
    for (const auto& test : testing::registry()) {
        const int before = testing::failures();
        test.body();
        const bool passed = testing::failures() == before;
        failedTests += passed ? 0 : 1;
        std::printf("[%s] %s\n", passed ? " OK " : "FAIL", test.name);
    }
    std::printf("\n%zu tests, %d failed\n", testing::registry().size(), failedTests);
    return failedTests == 0 ? 0 : 1;
}
