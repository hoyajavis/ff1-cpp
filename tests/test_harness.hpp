#ifndef FF1_TEST_HARNESS_HPP
#define FF1_TEST_HARNESS_HPP

#include <cstdlib>
#include <iostream>
#include <type_traits>

#if defined(_MSC_VER)
#include <crtdbg.h>
#endif

namespace ff1::test {

struct RuntimeGuard {
    RuntimeGuard() {
#if defined(_MSC_VER)
        _set_abort_behavior(0, _WRITE_ABORT_MSG | _CALL_REPORTFAULT);
#if defined(_DEBUG)
        _CrtSetReportMode(_CRT_ASSERT, _CRTDBG_MODE_FILE);
        _CrtSetReportFile(_CRT_ASSERT, _CRTDBG_FILE_STDERR);
        _CrtSetReportMode(_CRT_ERROR, _CRTDBG_MODE_FILE);
        _CrtSetReportFile(_CRT_ERROR, _CRTDBG_FILE_STDERR);
#endif
#endif
    }
};

inline const RuntimeGuard g_runtime_guard{};

inline int g_expect_failures = 0;

inline void report_assert_failure(const char* expr, const char* file, int line, const char* func) {
    std::cerr << "[FF1_ASSERT FAILED] " << file << ":" << line << " (" << func << "): " << expr << std::endl;
    std::cout.flush();
    std::cerr.flush();
    std::exit(1);
}

inline void report_expect_failure(const char* expr, const char* file, int line, const char* func) {
    ++g_expect_failures;
    std::cerr << "[FF1_EXPECT FAILED] " << file << ":" << line << " (" << func << "): " << expr << std::endl;
}

template <typename Lhs, typename Rhs>
inline void check_expect_eq(
    const Lhs& lhs,
    const Rhs& rhs,
    const char* lhs_expr,
    const char* rhs_expr,
    const char* file,
    int line,
    const char* func
) {
    if (!(lhs == rhs)) {
        ++g_expect_failures;
        std::cerr << "[FF1_EXPECT_EQ FAILED] " << file << ":" << line << " (" << func << "): "
                  << lhs_expr << " != " << rhs_expr;
        if constexpr (requires { std::cerr << lhs; std::cerr << rhs; }) {
            std::cerr << " (got " << lhs << " vs expected " << rhs << ")";
        }
        std::cerr << std::endl;
    }
}

inline int exit_code() {
    return (g_expect_failures == 0) ? 0 : 1;
}

} // namespace ff1::test

#define FF1_ASSERT(expr)                                                                 \
    do {                                                                                 \
        const bool ff1_assert_ok_ = static_cast<bool>(expr);                             \
        if (!ff1_assert_ok_) {                                                           \
            ::ff1::test::report_assert_failure(#expr, __FILE__, __LINE__, __func__);     \
        }                                                                                \
    } while (false)

#define FF1_EXPECT(expr)                                                                 \
    do {                                                                                 \
        const bool ff1_expect_ok_ = static_cast<bool>(expr);                             \
        if (!ff1_expect_ok_) {                                                           \
            ::ff1::test::report_expect_failure(#expr, __FILE__, __LINE__, __func__);     \
        }                                                                                \
    } while (false)

#define FF1_EXPECT_EQ(lhs, rhs)                                                          \
    ::ff1::test::check_expect_eq((lhs), (rhs), #lhs, #rhs, __FILE__, __LINE__, __func__)

#endif // FF1_TEST_HARNESS_HPP
