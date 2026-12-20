#pragma once
// Minimal dependency-free unit-test harness (keeps the build offline-friendly).
// Swap for GoogleTest/Catch2 later if desired; test bodies use similar macros.
#include <cmath>
#include <cstdio>
#include <functional>
#include <string>
#include <vector>

namespace testfw {

struct TestCase {
    const char* name;
    std::function<void()> fn;
};

inline std::vector<TestCase>& registry() {
    static std::vector<TestCase> r;
    return r;
}
inline int& failures() {
    static int f = 0;
    return f;
}

struct Registrar {
    Registrar(const char* n, std::function<void()> f) { registry().push_back({n, std::move(f)}); }
};

}  // namespace testfw

#define TF_CAT2(a, b) a##b
#define TF_CAT(a, b) TF_CAT2(a, b)
#define TEST_CASE(name)                                                          \
    static void TF_CAT(test_fn_, __LINE__)();                                    \
    static testfw::Registrar TF_CAT(test_reg_, __LINE__)(name, TF_CAT(test_fn_, __LINE__)); \
    static void TF_CAT(test_fn_, __LINE__)()

#define CHECK(cond)                                                                  \
    do {                                                                             \
        if (!(cond)) {                                                               \
            std::printf("  FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);            \
            ++testfw::failures();                                                    \
        }                                                                            \
    } while (0)

#define CHECK_NEAR(a, b, tol)                                                        \
    do {                                                                             \
        double va_ = (a), vb_ = (b);                                                 \
        if (!(std::fabs(va_ - vb_) <= (tol))) {                                      \
            std::printf("  FAIL %s:%d: %s = %.12g, expected %.12g (tol %g)\n", __FILE__, \
                        __LINE__, #a, va_, vb_, (double)(tol));                      \
            ++testfw::failures();                                                    \
        }                                                                            \
    } while (0)

#define CHECK_THROWS(expr)                                                           \
    do {                                                                             \
        bool thrown_ = false;                                                        \
        try { (void)(expr); } catch (...) { thrown_ = true; }                        \
        if (!thrown_) {                                                              \
            std::printf("  FAIL %s:%d: expected exception from %s\n", __FILE__, __LINE__, #expr); \
            ++testfw::failures();                                                    \
        }                                                                            \
    } while (0)
