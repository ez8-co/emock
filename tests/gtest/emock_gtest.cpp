#include <gtest/gtest.h>
#include <emock/emock.hpp>
#include <stdexcept>
#include <string>
#ifdef _WIN32
#include <Windows.h>
#else
#include <unistd.h>
#endif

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

EMOCK_TEST_NOINLINE int chain_target(int x) { return x; }
static int chain_stub_a(int x) { return x + 10; }
static int chain_stub_b(int x) { return x + 20; }

TEST_F(EmockSuite, WillThenInvokeChaining) {
    EMOCK(chain_target)
        .stubs()
        .will(invoke(chain_stub_a))
        .then(invoke(chain_stub_b));

    EXPECT_EQ(chain_target(1), 11);
    EXPECT_EQ(chain_target(1), 21);
    EXPECT_EQ(chain_target(1), 21);
    emock::verify();
}

EMOCK_TEST_NOINLINE double double_target(double x) { return x; }

TEST_F(EmockSuite, FloatEqualityConstraint) {
    EMOCK(double_target)
        .expects(once())
        .with(eq(3.5))
        .will(returnValue(7.0));
    EXPECT_DOUBLE_EQ(double_target(3.5), 7.0);
    emock::verify();
}

struct OverloadTarget {
    EMOCK_TEST_NOINLINE static int sfunc(int x) { return x + 1; }
    EMOCK_TEST_NOINLINE static double sfunc(double x) { return x + 1.0; }
    EMOCK_TEST_NOINLINE virtual int vbar(int x) { return x + 2; }
    EMOCK_TEST_NOINLINE virtual double vbar(double x) { return x + 2.0; }
    virtual ~OverloadTarget() {}
};

TEST_F(EmockSuite, OverloadStaticAndVirtualMethods) {
    EMOCK((int (*)(int))&OverloadTarget::sfunc)
        .stubs()
        .will(returnValue(100));
    EXPECT_EQ(OverloadTarget::sfunc(0), 100);
    emock::verify();

    EMOCK((double (*)(double))&OverloadTarget::sfunc)
        .stubs()
        .will(returnValue(101.0));
    EXPECT_DOUBLE_EQ(OverloadTarget::sfunc(0.0), 101.0);
    emock::verify();

    OverloadTarget target;
    EMOCK(static_cast<int (OverloadTarget::*)(int)>(&OverloadTarget::vbar))
        .stubs()
        .will(returnValue(200));
    EXPECT_EQ(target.vbar(0), 200);
    emock::verify();

    EMOCK(static_cast<double (OverloadTarget::*)(double)>(&OverloadTarget::vbar))
        .stubs()
        .will(returnValue(201.0));
    EXPECT_DOUBLE_EQ(target.vbar(0.0), 201.0);
    emock::verify();
}

struct MultiMemberTarget {
    EMOCK_TEST_NOINLINE void bar1(int) {}
    EMOCK_TEST_NOINLINE int bar3() { return 0; }
};

static int g_bar1_called = 0;
static void EMOCK_API mock_bar1_fn(MultiMemberTarget*, int v) {
    g_bar1_called = v;
}

TEST_F(EmockSuite, MultipleMemberMocksInSingleTest) {
    g_bar1_called = 0;
    MultiMemberTarget foo;
    EMOCK(&MultiMemberTarget::bar1)
        .stubs()
        .will(invoke(mock_bar1_fn));
    EMOCK(&MultiMemberTarget::bar3)
        .stubs()
        .will(returnValue(1));

    foo.bar1(42);
    EXPECT_EQ(g_bar1_called, 42);
    EXPECT_EQ(foo.bar3(), 1);
    emock::verify();
}

TEST_F(EmockSuite, CrossModuleSystemApiMock) {
#ifdef _WIN32
    // GetTickCount is imported via cross-module FF 25 IAT thunk into kernel32.dll (>2GB away on x64)
    EMOCK(GetTickCount)
        .expects(once())
        .will(returnValue(static_cast<DWORD>(123456)));
    EXPECT_EQ(GetTickCount(), static_cast<DWORD>(123456));
    emock::verify();
#elif defined(__APPLE__)
    GTEST_SKIP() << "macOS dyld_shared_cache system library pages are kernel-enforced read-only";
#else
    // getpid is imported via shared libc (PLT/GOT on ELF)
    EMOCK(getpid)
        .expects(once())
        .will(returnValue(static_cast<pid_t>(42424)));
    EXPECT_EQ(getpid(), static_cast<pid_t>(42424));
    emock::verify();
#endif
}

struct NonCopyableStream {
    std::string buf;
    NonCopyableStream() = default;
    NonCopyableStream(const NonCopyableStream&) = delete;
    NonCopyableStream& operator=(const NonCopyableStream&) = delete;

    EMOCK_TEST_NOINLINE NonCopyableStream& operator<<(const std::string& s) {
        buf += s;
        return *this;
    }
    EMOCK_TEST_NOINLINE NonCopyableStream& operator<<(int v) {
        buf += std::to_string(v);
        return *this;
    }
};

static NonCopyableStream& EMOCK_API mock_stream_shift_str(NonCopyableStream* self, const std::string& s) {
    self->buf += "[mock:" + s + "]";
    return *self;
}

TEST_F(EmockSuite, NonCopyableReferenceReturnOperatorOverload) {
    NonCopyableStream stream;
    EMOCK((NonCopyableStream& (NonCopyableStream::*)(const std::string&))&NonCopyableStream::operator<<)
        .expects(once())
        .will(invoke(mock_stream_shift_str));

    NonCopyableStream& ret = (stream << std::string("hello"));
    EXPECT_EQ(&ret, &stream);
    EXPECT_EQ(stream.buf, "[mock:hello]");
    emock::verify();
}
