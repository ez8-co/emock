<p align="right"><a href="./README.md">简体中文</a> · <a href="https://emock-docs.vercel.app">Online Docs (EN / 中文)</a></p>

<p align="center">
  <img src="./doc/logo.png" alt="EMOCK Logo" width="440" />
</p>

<h3 align="center">Mock Any C/C++ Function with One Macro · 5-Byte x64 Trampolines · Zero Dependencies</h3>

<p align="center">
  <a href="https://github.com/ez8-co/emock/blob/master/LICENSE"><img src="https://img.shields.io/badge/license-Apache%202-brightgreen.svg?style=flat" alt="license" /></a>
  <a href="https://github.com/ez8-co/emock/actions/workflows/ci.yml"><img src="https://github.com/ez8-co/emock/actions/workflows/ci.yml/badge.svg" alt="CI" /></a>
  <a href="https://emock-docs.vercel.app"><img src="https://img.shields.io/badge/docs-emock--docs.vercel.app-2563eb.svg?style=flat" alt="Docs" /></a>
  <a href="https://doi.org/10.5281/zenodo.25835169"><img src="https://img.shields.io/badge/DOI-10.5281%2Fzenodo.25835169-059669.svg?style=flat" alt="Zenodo DOI" /></a>
</p>

<p align="center">
  <a href="https://emock-docs.vercel.app"><b>📖 Documentation</b></a> ·
  <a href="./SKILL.md"><b>🤖 Coding-Agent Skill</b></a> ·
  <a href="#documentation--manual"><b>⚡ DSL Cheat Sheet</b></a> ·
  <a href="https://doi.org/10.5281/zenodo.25835169"><b>📄 Technical Preprint</b></a>
</p>

---

- EMOCK is next generation easy-to-use C++ Mock Library based on mockcpp.
  - **[Easy to Use]** only one MACRO, without extra studies.
  - **[No Dependencies]** unless STL and std C libraries.
  - **[Cross Platform]** support popular OS (both x86 & x64, *nix/windows/macOS).
  - **[Fully Support]** support all kinds of functions.
  - **[No Intrusions]** no need to modify any source code.

## Recently supported

- :earth_asia: **Multi-architecture ISA support**: **x86 / x86_64, ARM64 (Apple Silicon & Linux ARM64), ARM32 (ARM/Thumb-2), RISC-V (RV64/RV32), LoongArch (LA64/LA32), and MIPS (MIPS64/MIPS32)** with W^X-safe trampoline pages and Android/musl `_Unwind_Backtrace` support
- :shield: **MSVC Incremental Linking (ILT) jump-chain tracing**: safely resolves `E9`/`EB` thunk chains on x86/x64 so patching never corrupts adjacent 5-byte ILT stubs
- :rocket: **C++17+ `noexcept` support**: free (including variadic), member, and `const`-member `noexcept` function pointers
- :cow: **Declaration-free reflection mocking**: `extern "C"` symbol lookup (`EMOCK("{int}c_func")`) and Linux ELF `SHT_SYMTAB` + `SHT_DYNSYM` (static/internal & stripped `.so` symbols)
- :mag: **Constraint-mismatch auto-location & `[Auto-Fix]` hints**: automatically diagnoses missing implicit `this` shifts, `eq(const char*)` pointer-vs-content bugs (suggesting `smirror`), and `.caller()` mismatches
- :white_check_mark: **GoogleTest default suite**: CMake `-DEMOCK_BUILD_TESTS=ON` auto-fetches GoogleTest v1.14.0 via `FetchContent` and registers CTest
- :zap: **Lazy stack-backtrace `.caller(...)` matching**: zero overhead when unused, return-address caching, exact & wildcard (`"Class::*"`) matching
- :sparkles: **`emock::verify()` / `emock::reset()` shorthand** (100% compatible with `GlobalMockObject::verify()` / `reset()`)
- all-in-one `EMOCK` macro (no-need to do IoC for virtual member functions)
- support mocking variadic function, e.g. `int test(int a, ...)`
- support mocking overloaded member functions under Windows
- reduce warning of getting address of virtual method under Linux
- trampoline that extend `this` pointer as first argument for member functions under Windows
- :clap: `near jump + trampoline` under x64 avoid unexcepted coverage by long jump

## Roadmap
- Pure DWARF `.debug_info` fallback for stripped static symbols without `.symtab`

## Feature matrix

### comparision with popular mock libraries

- some of the conclusion below may be not exactly, contact me to correct if there were mistakes

<table style="text-align: center">
   <tr>
      <td></td>
      <td colspan="3">Platform</td>
      <td colspan="3">Member function</td>
      <td colspan="3">General function</td>
      <td>Misc</td>
   </tr>
   <tr>
      <td>Library</td>
      <td>Linux</td>
      <td>Windows</td>
      <td>MacOS</td>
      <td>Virtual</td>
      <td>Normal</td>
      <td>Static</td>
      <td>Global</td>
      <td>Variadic</td>
      <td>Template</td>
      <td>Intrusion-free</td>
   </tr>
   <tr>
      <td><a href="https://github.com/ez8-co/emock"><strong>EMOCK</strong></a></td>
      <td>:white_check_mark:</td>
      <td>:white_check_mark:</td>
      <td>:white_check_mark:</td>
      <td>:white_check_mark:</td>
      <td>:white_check_mark:</td>
      <td>:white_check_mark:</td>
      <td>:white_check_mark:</td>
      <td>:white_check_mark:</td>
      <td>:white_check_mark:</td>
      <td>:white_check_mark:</td>
   </tr>
   <tr>
      <td><a href="https://github.com/cpputest/cpputest">CppUMock</a></td>
      <td>:white_check_mark:</td>
      <td>:white_check_mark:</td>
      <td>:x:</td>
      <td>:white_check_mark:</td>
      <td>:x:</td>
      <td>:white_check_mark:</td>
      <td>:white_check_mark:</td>
      <td>:white_check_mark:</td>
      <td>:white_check_mark:</td>
      <td>:x:<sup>[0]</sup></td>
   </tr>
   <tr>
      <td><a href="https://github.com/sinojelly/mockcpp">mockcpp</a></td>
      <td>:white_check_mark:</td>
      <td>:white_check_mark:</td>
      <td>:x:</td>
      <td>:white_check_mark:</td>
      <td>:x:</td>
      <td>:white_check_mark:</td>
      <td>:white_check_mark:</td>
      <td>:x:</td>
      <td>:white_check_mark:</td>
      <td>:x:<sup>[1]</sup></td>
   </tr>
   <tr>
      <td><a href="https://github.com/google/googletest/tree/master/googlemock">googlemock</a></td>
      <td>:white_check_mark:</td>
      <td>:white_check_mark:</td>
      <td>:white_check_mark:</td>
      <td>:white_check_mark:</td>
      <td>:x:</td>
      <td>:x:</td>
      <td>:x:</td>
      <td>:x:</td>
      <td>:x:</td>
      <td>:x:<sup>[2]</sup></td>
   </tr>
   <tr>
      <td><a href="https://github.com/tpounds/mockitopp">mockitopp</a></td>
      <td>:white_check_mark:</td>
      <td>:white_check_mark:</td>
      <td>:x:</td>
      <td>:white_check_mark:</td>
      <td>:x:</td>
      <td>:x:</td>
      <td>:x:</td>
      <td>:x:</td>
      <td>:x:</td>
      <td>:x:<sup>[1]</sup></td>
   </tr>
   <tr>
      <td><a href="https://github.com/hjagodzinski/C-Mock">C-Mock</a></td>
      <td>:white_check_mark:</td>
      <td>:x:</td>
      <td>:x:</td>
      <td>:white_check_mark:</td>
      <td>:white_check_mark:</td>
      <td>:white_check_mark:</td>
      <td>:white_check_mark:</td>
      <td>:x:</td>
      <td>:x:</td>
      <td>:x:<sup>[1]</sup></td>
   </tr>
   <tr>
      <td><a href="https://github.com/gzc9047/CppFreeMock">CppFreeMock</a></td>
      <td>:white_check_mark:</td>
      <td>:x:</td>
      <td>:x:</td>
      <td>:white_check_mark:</td>
      <td>:white_check_mark:</td>
      <td>:white_check_mark:</td>
      <td>:white_check_mark:</td>
      <td>:white_check_mark:</td>
      <td>:white_check_mark:</td>
      <td>:x:<sup>[1]</sup></td>
   </tr>
</table>

- NOTES:
  - <sup>[0]</sup>: need IoC setter and override virtual functions of base class
  - <sup>[1]</sup>: need declarartion of interface(with pure virtual funtions), not support hybrid class (virtual & normal mem_fun at same time)
  - <sup>[2]</sup>: need IoC setter and declaration of mock interface contains mem_fun with same arg list and return type that to be tested 
  - <sup>[0]</sup><sup>[1]</sup><sup>[2]</sup>: cannot test embedded object or reference

### comparison with libraries those using api hook tech

<table style="text-align: center">
   <tr>
      <td>Library</td>
      <td>Jump-safe</td>
      <td>Visible of this pointer[Windows]</td>
      <td>Comment</td>
   </tr>
   <tr>
      <td><a href="https://github.com/ez8-co/emock"><strong>EMOCK</strong></a></td>
      <td>:white_check_mark:</td>
      <td>:white_check_mark:</td>
      <td>Use trampoline (5 bytes)</td>
   </tr>
   <tr>
      <td><a href="https://github.com/sinojelly/mockcpp">mockcpp</a></td>
      <td>:x:</td>
      <td>:x:</td>
      <td>Long jump under x64 (14 bytes)</td>
   </tr>
   <tr>
      <td><a href="https://github.com/gzc9047/CppFreeMock">CppFreeMock</a></td>
      <td>:x:</td>
      <td>:x:</td>
      <td>Long jump under x64 (14 bytes)</td>
   </tr>
</table>

- EMOCK should also work under \*nix(UNIX, Android, MacOS and iOS), or maybe need minor adaptation.

## Quick view

#### Global function

  ```cpp
      // function to be tested
      int target_func(int x);

      // how to mock
      EMOCK(target_func)
          .stubs()
          .with(any())
          .will(returnValue(1));

      // assert return 1
      ASSERT_EQ(target_func(0), 1);
  ```

#### Member functions

  ```cpp
      // member functions to be tested
      class Foo
      {
      public:
          void bar1(int);
          virtual void bar2(double);
          static int bar3();
      };

      ////////////////////////////////////

      // mock functions specified to be called
      void EMOCK_API mock_bar1(Foo* obj, int) {
          // ...
      }
      void EMOCK_API mock_bar2(Foo* obj, double) {
          // ...
      }

      // how to mock kinds of member functions
      EMOCK(&Foo::bar1)
          .stubs()
          .will(invoke(mock_bar1)); // invoke user denfined mocker instead of return value
      EMOCK(&Foo::bar2) // virtual mem_fun isn't special
          .stubs()
          .will(invoke(mock_bar2));
      EMOCK(Foo::bar3) // static mem_fun is like global function
          .stubs()
          .will(returnValue(1));
  ```

#### Overloaded member functions

  ```cpp
      // overloaded function to be tested
      int foobar(int x) {
          return x;
      }
      double foobar(double x) {
          return x;
      }

      // how to mock overloaded functions
      EMOCK((int (*)(int))foobar)
          .stubs()
          .will(returnValue(1));
      EMOCK(static_cast<double (*)(double)>(foobar))
          .stubs()
          .will(returnValue(1.0));

      // overloaded member functions to be tested
      class Foo
      {
      public:
          void bar(int);
          void bar(double);
      };

      // how to mock overloaded member functions
      EMOCK((void (Foo::*)(int))&Foo::bar)
          .expects(once()); // call only once
      EMOCK(static_cast<void (Foo::*)(double)>(&Foo::bar))
          .expects(never()); // won't be called
  ```

## Documentation & Manual

- **Interactive Documentation Site (EN / 中文): [https://emock-docs.vercel.app](https://emock-docs.vercel.app)**

#### Full DSL Cheat Sheet

```cpp
EMOCK(function / &Class::method / "function signature")
    .stubs() | .defaults() | .expects( never() | once() | exactly(3) | atLeast(3) | atMost(3) )
    [.caller("caller_name" | "Class::method" | "Class::*")]
    [.before("some-mocker-id")]
    [.with( any() | eq(3) | neq(3) | gt(3) | lt(3) | spy(var_out) | checkWith(check_func)
          | processWith(proc_func) | outBound(var_out [, constraint])
          | outBoundP(var_out_addr [, var_size] [, constraint])
          | mirror(var_in_addr, var_size) | smirror(c_str)
          | contains(str) | startWith(str) | endWith(str) )
     | .which(index_1_based, constraint)]
    [.after("some-mocker-id")]
    [.will( returnValue(1) | repeat(1, 20) | returnObjectList(r1, r2)
          | invoke(func_stub) | ignoreReturnValue()
          | increase(from, to) | increase(from) | throws(exception) | die(3) )]
    [.then(returnValue(2))]
    [.id("some-mocker-id")];

emock::verify(); // Verify expectations (alias for GlobalMockObject::verify())
emock::reset();  // Restore original functions (alias for GlobalMockObject::reset())
```

## Thanks

- EMOCK is evolved from mockcpp
- credit to author & contributor of mockcpp:
  - [Darwin Yuan: darwin.yuan@gmail.com](https://github.com/godsme)
  - [Chen Guodong: sinojelly@gmail.com](https://github.com/sinojelly)
- initial version is imported from [mockcpp@bitbucket](https://bitbucket.org/godsme/mockcpp)

## Acknowledged issues

- work with `valgrind`
  - add `--smc-check=all` to avoid invalidation of dynamically-generated code (API hook).
  - unable to mock `syscall` related functions (e.g. `gettimeofday`) yet.

## What's more

- Please feel free to use EMOCK.
- Looking forward to your feeback.[create new issues](https://github.com/ez8-co/emock/issues/new).

## Citation

If you use EMOCK in your research or engineering projects, please cite our technical preprint:

```bibtex
@misc{zhang2026emock,
  title     = {EMOCK: Non-Intrusive Cross-Platform C/C++ Mocking via 5-Byte Short-Jump Trampolines, Lazy Caller Matching, and Agent-Native Skill Design},
  author    = {Zhang, Wei},
  year      = {2026},
  publisher = {Zenodo},
  doi       = {10.5281/zenodo.25835169},
  url       = {https://doi.org/10.5281/zenodo.25835169}
}
```
