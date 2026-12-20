#include <cstdio>

#include "test_framework.hpp"

int main() {
    int failed_cases = 0;
    for (const auto& tc : testfw::registry()) {
        int before = testfw::failures();
        tc.fn();
        bool ok = testfw::failures() == before;
        if (!ok) ++failed_cases;
        std::printf("[%s] %s\n", ok ? " OK " : "FAIL", tc.name);
    }
    std::printf("\n%zu test cases, %d failed\n", testfw::registry().size(), failed_cases);
    return failed_cases == 0 ? 0 : 1;
}
