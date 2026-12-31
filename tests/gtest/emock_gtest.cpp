#include <gtest/gtest.h>
#include <emock/emock.hpp>
#include <stdexcept>
#include <string>

#ifdef _MSC_VER
#define EMOCK_TEST_NOINLINE __declspec(noinline)
#else
#define EMOCK_TEST_NOINLINE __attribute__((noinline))
#endif

extern "C" EMOCK_TEST_NOINLINE int emock_c_helper(int x) {
    return x + 100;
}

EMOCK_TEST_NOINLINE int noexcept_free_fn(int x) noexcept {
    return x * 2;
}

EMOCK_TEST_NOINLINE int low_level_io(int x) {
    return x * 10;
}

EMOCK_TEST_NOINLINE int auth_caller(int x) {
    int r = low_level_io(x);
    return r;
}

struct DemoService {
    int bias = 50;
    EMOCK_TEST_NOINLINE int compute_regular(int x) {
        if (x == -999999) throw std::runtime_error("unreachable");
        return bias + x;
    }
    EMOCK_TEST_NOINLINE int compute_noexcept(int x) noexcept { return bias + x; }
    EMOCK_TEST_NOINLINE int compute_const_noexcept(int x) const noexcept { return bias + x * 2; }
    EMOCK_TEST_NOINLINE int call_io(int x) { int r = low_level_io(x); return r; }
};

class EmockSuite : public ::testing::Test {
protected:
    void TearDown() override {
        emock::reset();
    }
};

TEST_F(EmockSuite, NoexceptFreeAndMemberFunctions) {
    EMOCK(noexcept_free_fn)
        .expects(once())
        .with(eq(5))
        .will(returnValue(777));
    EXPECT_EQ(noexcept_free_fn(5), 777);

    DemoService svc;
    EMOCK(&DemoService::compute_noexcept)
        .expects(once())
        .with(any(), eq(3))
        .will(returnValue(888));
    EXPECT_EQ(svc.compute_noexcept(3), 888);

    EMOCK(&DemoService::compute_const_noexcept)
        .expects(once())
        .with(any(), eq(4))
        .will(returnValue(999));
    EXPECT_EQ(svc.compute_const_noexcept(4), 999);

    emock::verify();
}

TEST_F(EmockSuite, ExternCSymbolReflectionMock) {
    EMOCK("{int}emock_c_helper")
        .expects(once())
        .will(returnValue(4242));
    EXPECT_EQ(emock_c_helper(7), 4242);
    emock::verify();
}

TEST_F(EmockSuite, LazyCallerMatching) {
    DemoService svc;
    EMOCK(low_level_io).expects(once()).caller("auth_caller").will(returnValue(111));
    EMOCK(low_level_io).expects(once()).caller("DemoService::*").will(returnValue(222));
    EXPECT_EQ(auth_caller(1), 111);
    EXPECT_EQ(svc.call_io(1), 222);
    emock::verify();
}

TEST_F(EmockSuite, ConstraintMismatchAutoDiagnostics) {
    DemoService svc;
    // Deliberately forget `any()` for implicit `this` to trigger Auto-Fix Hint!
    EMOCK(&DemoService::compute_regular)
        .expects(once())
        .with(eq(3))
        .will(returnValue(123));

    bool caught = false;
    try {
        svc.compute_regular(3);
    } catch (const std::exception& ex) {
        caught = true;
        std::string msg = ex.what();
        EXPECT_NE(msg.find("Diagnostics & Auto-Fix Hints"), std::string::npos);
        EXPECT_NE(msg.find("[Auto-Fix]"), std::string::npos);
        EXPECT_NE(msg.find("any()"), std::string::npos);
    }
    EXPECT_TRUE(caught);
}
