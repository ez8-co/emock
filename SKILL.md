---
name: emock
description: Non-intrusive C/C++ unit-test mocking with EMOCK (5-byte x64 trampolines, zero IoC). Use when writing or fixing C/C++ tests with EMOCK(...), matchers, out-params, ordering, caller filters, or MSVC/GCC build flags.
---

# EMOCK Coding-Agent Skill

Always `#include <emock/emock.hpp>` and end every test with `emock::verify(); emock::reset();` (or RAII `TearDown`).

## 1. Member, Virtual, Overload & Private Functions (Concrete Patterns)
- **Virtual / non-static member** (NO subclass/IoC; **arg #1 in `.with(...)` is ALWAYS `this`**):
  ```cpp
  EMOCK(&Calculator::compute).expects(once()).with(any(), eq(5)).will(returnValue(888));
  emock::verify(); emock::reset();
  ```
- **Custom `invoke(...)` stub for non-static member** (MUST use `EMOCK_API` and `Cls* self` as arg #1):
  ```cpp
  int EMOCK_API my_add_stub(Calculator* self, int x) { return self->bias + x + 10; }
  EMOCK(&Calculator::add).expects(once()).will(invoke(my_add_stub));
  ```
- **`const` or overloaded member** (explicit member-function pointer cast):
  ```cpp
  EMOCK((int (Calculator::*)(int) const)&Calculator::get).stubs().will(returnValue(99));
  ```
- **Private / internal function by symbol string** (no `&Cls::priv` needed):
  ```cpp
  EMOCK("{int}!MyService::priv").expects(once()).will(returnValue(42));
  ```

## 2. Exact Clause Order (`.before` BEFORE `.with`, `.after` AFTER `.with`)
```cpp
EMOCK(db_query)
    .expects(once())
    .before("closed")
    .with(startWith("SELECT"))
    .after("connected")
    .will(returnValue(1))
    .id("queried");
```
Modes: `.expects(once() / never() / exactly(n) / atLeast(n) / atMost(n))`, `.stubs()`, `.defaults()`.

## 3. Matchers, Out-Params, Caller & Chained Stubs (Exact Names)
- **Custom predicate** (MUST be `checkWith`, NEVER `check`):
  ```cpp
  EMOCK(send_packet).expects(once()).with(checkWith(is_valid_port)).will(returnValue(0));
  ```
- **C-string content match** (MUST be `smirror`, NEVER `eq` on `const char*`):
  ```cpp
  EMOCK(send_cmd).expects(once()).with(smirror("POST")).will(returnValue(0));
  ```
- **Pointer out-param** (`outBoundP(&val)` for `T*`, `outBound(val)` for `T&`, `spy(var)` to capture, `mirror(ptr, sz)` for raw bytes):
  ```cpp
  int v = 999;
  EMOCK(fill).expects(once()).with(eq(5), outBoundP(&v)).will(returnValue(1));
  ```
- **Match only k-th arg (1-based)** without listing `any()`:
  ```cpp
  EMOCK(configure_socket).expects(once()).which(4, gt(1000)).will(returnValue(true));
  ```
- **Caller filter** (exact `"func"`, `"Cls::method"`, or wildcard `"Cls::*"`):
  ```cpp
  EMOCK(low_level_io).expects(once()).caller("CallerService::*").will(returnValue(444));
  ```
- **Sequential retry + exception** (`repeat(val, count)`, `returnObjectList(...)`, `increase(from, to)`, `throws(ex)`, `die(code)`):
  ```cpp
  EMOCK(http_send).stubs().will(repeat(-1, 2)).then(returnValue(200)).then(throws(std::runtime_error("reset")));
  ```

## 4. Build Flags & Inline / Tail-Call Caveat
- Inlined or tail-call-eliminated functions cannot be intercepted at runtime.
- **Windows MSVC x64 test flags**: `/Od /Ob0 /Zi /vmg /DMSVC_VMG_ENABLED /DWIN64` and linker `/DEBUG`.
- **Linux / macOS x64 test flags**: `-O0 -fno-inline -g` (add `-rdynamic` on Linux for `.caller()`).
