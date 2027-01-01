<p align="center">
  <b>English</b> ·
  <a href="./README_zh.md">简体中文</a> ·
  <a href="./doc/README_ja.md">日本語</a> ·
  <a href="./doc/README_ko.md">한국어</a> ·
  <a href="./doc/README_de.md">Deutsch</a> ·
  <a href="./doc/README_fr.md">Français</a> ·
  <a href="./doc/README_es.md">Español</a>
</p>

<p align="center">
  <img src="./doc/logo.png" alt="EMOCK Logo" width="440" />
</p>

<h3 align="center">Non-Intrusive Cross-Platform C/C++ Mocking · 4/5-Byte Short-Jump Trampolines · Zero Dependencies</h3>

<p align="center">
  <a href="https://github.com/ez8-co/emock/blob/master/LICENSE"><img src="https://img.shields.io/badge/license-Apache%202.0-brightgreen.svg?style=flat" alt="license" /></a>
  <a href="https://github.com/ez8-co/emock/actions/workflows/ci.yml"><img src="https://img.shields.io/badge/CI-8%2F8%20Archs%20Passing-2ea44f?style=flat" alt="CI" /></a>
  <a href="https://emock-docs.vercel.app"><img src="https://img.shields.io/badge/docs-emock--docs.vercel.app-2563eb.svg?style=flat" alt="Docs" /></a>
  <a href="https://doi.org/10.5281/zenodo.25835169"><img src="https://img.shields.io/badge/DOI-10.5281%2Fzenodo.25835169-059669.svg?style=flat" alt="Zenodo DOI" /></a>
</p>

<p align="center">
  <a href="https://emock-docs.vercel.app"><b>📖 Online Docs</b></a> ·
  <a href="./SKILL.md"><b>🤖 Coding-Agent Skill</b></a> ·
  <a href="#full-dsl-cheat-sheet"><b>⚡ DSL Cheat Sheet</b></a> ·
  <a href="https://doi.org/10.5281/zenodo.25835169"><b>📄 Technical Paper</b></a>
</p>

---

**EMOCK** is a modern, zero-dependency, non-intrusive C/C++ mocking library evolved from `mockcpp`. Mock global C functions, variadic functions, template instantiations, static methods, non-virtual methods, virtual methods, overloaded methods, and private functions — **with a single `EMOCK(...)` macro and zero production code changes**.

## Key Highlights

- **Multi-Architecture ISA Support**: Native patching and W^X-safe trampolines for **x86 / x86_64**, **ARM64 (Apple Silicon & Linux)**, **ARM32 (ARM & Thumb-2)**, **RISC-V (RV64 & RV32)**, **LoongArch (LA64 & LA32)**, and **MIPS (MIPS64 & MIPS32)**.
- **4/5-Byte Short-Jump Trampolines**: Near-allocated executable trampoline pages avoid overwriting adjacent short functions (5 bytes on x86_64 vs. 14 bytes; 4 bytes on ARM64/RISC-V/LoongArch).
- **MSVC Incremental Linking (ILT) Safe**: Automatically traces `E9`/`EB` jump-thunk chains on x86/x64 so patching never corrupts neighboring 5-byte ILT stubs.
- **C++17+ `noexcept` Support**: Full support for free (including variadic), non-static member, and `const` member `noexcept` function pointers.
- **Declaration-Free Reflection Mocking**: Mock `extern "C"` and private/internal functions by symbol signature (`EMOCK("{int}c_func")`), backed by ELF `SHT_SYMTAB` + `SHT_DYNSYM`, Mach-O `LC_SYMTAB`, and Windows DbgHelp PDB.
- **Lazy `.caller(...)` Matching**: Zero overhead when unused, return-address caching, exact & wildcard (`"Class::*"`) matching, with `_Unwind_Backtrace` fallback for Android/musl.
- **Auto-Diagnostics & `[Auto-Fix]` Hints**: Automatically detects missing implicit `this` arguments, `eq(const char*)` pointer comparisons (suggesting `smirror`), and `.caller()` mismatches.
- **GoogleTest & CTest Out of the Box**: Configure with `-DEMOCK_BUILD_TESTS=ON` (or `-DEMOCK_XUNIT=STDEXCEPT|gtest|cpputest|cppunit`).

## Supported Platforms & CPU Architectures

| Architecture | Short Jump | Long Jump / Trampoline | Operating Systems | CI Verified |
| :--- | :---: | :---: | :--- | :---: |
| **x86_64** | 5 B (`E9 rel32`, ±2 GiB) | 14 B (`FF 25 [rip+0]`) | Linux, macOS, Windows | ✅ Native |
| **x86 (i386)** | 5 B (`E9 rel32`) | 5 B + `__thiscall` trampoline | Linux, Windows | ✅ Supported |
| **ARM64 (AArch64)** | 4 B (`B imm26`, ±128 MiB) | 16 B (`LDR x16, #8; BR x16`) | macOS (Apple Silicon), Linux, Android, Windows | ✅ Native (macOS & Linux) |
| **ARM32 (ARM / Thumb-2)** | — | 8 B ARM / 8–10 B Thumb-2 | Linux, Android | ✅ QEMU (`qemu-arm`) |
| **RISC-V (RV64 / RV32)** | 4 B (`JAL x0`, ±1 MiB) | 20 B RV64 / 16 B RV32 | Linux | ✅ QEMU (`qemu-riscv64`) |
| **LoongArch (LA64 / LA32)** | 4 B (`B offs26`, ±128 MiB) | 20 B LA64 / 12 B LA32 (pure insns) | Linux | ✅ Supported |
| **MIPS (MIPS64 / MIPS32)** | — | 32 B MIPS64 / 16 B MIPS32 (`$t9` PIC) | Linux | ✅ QEMU (`qemu-mips64el`) |

## Quick Start

### Build & Run Tests (CMake)

```bash
git clone https://github.com/ez8-co/emock.git
cmake -S emock -B emock/build -DCMAKE_BUILD_TYPE=Release -DEMOCK_BUILD_TESTS=ON
cmake --build emock/build --config Release --parallel
ctest --test-dir emock/build -C Release --output-on-failure
```

### Integrate into Your CMake Project

```cmake
add_subdirectory(third_party/emock)

add_executable(my_tests test_main.cpp)
target_include_directories(my_tests PRIVATE third_party/emock/include)
target_link_libraries(my_tests PRIVATE emock)

if(MSVC)
  target_compile_options(my_tests PRIVATE /vmg /Zi /Ob0)
  target_compile_definitions(my_tests PRIVATE MSVC_VMG_ENABLED WIN64)
  target_link_options(my_tests PRIVATE /DEBUG)
else()
  target_compile_options(my_tests PRIVATE -g -fno-inline)
  if(UNIX AND NOT APPLE)
    target_link_options(my_tests PRIVATE -rdynamic)
  endif()
endif()
```

## Quick Examples

### Global & C Functions

```cpp
#include <emock/emock.hpp>

int foobar(int x) { return x; }

EMOCK(foobar)
    .expects(once())
    .with(any())
    .will(returnValue(1));

ASSERT_EQ(foobar(0), 1);
emock::verify();
emock::reset();
```

### Member, Virtual & Static Functions

```cpp
class Foo {
public:
    void bar1(int);
    virtual void bar2(double);
    static int bar3();
};

// For non-static member functions, arg #1 is the live `this` pointer
void EMOCK_API mock_bar1(Foo* self, int x) { /* ... */ }
void EMOCK_API mock_bar2(Foo* self, double d) { /* ... */ }

EMOCK(&Foo::bar1).stubs().will(invoke(mock_bar1));
EMOCK(&Foo::bar2).stubs().will(invoke(mock_bar2)); // Virtual needs no IoC
EMOCK(Foo::bar3).stubs().will(returnValue(1));     // Static has no `this`
```

### Overloaded Functions & Methods

```cpp
EMOCK((int (*)(int))foobar).stubs().will(returnValue(1));
EMOCK(static_cast<double (*)(double)>(foobar)).stubs().will(returnValue(1.0));

EMOCK((void (Foo::*)(int))&Foo::bar).expects(once());
EMOCK(static_cast<void (Foo::*)(double)>(&Foo::bar)).expects(never());
```

### Chained Stubs & Lazy `.caller(...)` Matching

```cpp
// Chain sequential stub invocations
EMOCK(fetch_status)
    .stubs()
    .will(invoke(first_stub))
    .then(invoke(second_stub));

// Return different values depending on the direct caller
EMOCK(low_level_io).expects(once()).caller("auth_caller").will(returnValue(111));
EMOCK(low_level_io).expects(once()).caller("DemoService::*").will(returnValue(222));
```

### Reflection Mocking by Symbol Signature

```cpp
EMOCK("{int}c_helper_func").expects(once()).will(returnValue(42));
EMOCK("!{int}*::foo::bar(double)@x??").stubs().will(returnValue(1));
```

Format: `[[__cdecl|__stdcall|__thiscall]#]|[!] [{<return_type>}] [<namespace>::] [<class>::] <function> [(<argument_list>)] [@<library>]`
- Wildcards `*` and `?` are supported; `!` is shorthand for `EMOCK_API`; `@` filters by shared library / module name.

## Feature Matrix

| Library | Linux | Windows | macOS | Virtual | Normal | Static | Global | Variadic | Template | Non-Intrusive |
| :--- | :---: | :---: | :---: | :---: | :---: | :---: | :---: | :---: | :---: | :---: |
| **[EMOCK](https://github.com/ez8-co/emock)** | ✅ | ✅ | ✅ | ✅ | ✅ | ✅ | ✅ | ✅ | ✅ | ✅ |
| [CppUMock](https://github.com/cpputest/cpputest) | ✅ | ✅ | ❌ | ✅ | ❌ | ✅ | ✅ | ✅ | ✅ | ❌<sup>[0]</sup> |
| [mockcpp](https://github.com/sinojelly/mockcpp) | ✅ | ✅ | ❌ | ✅ | ❌ | ✅ | ✅ | ❌ | ✅ | ❌<sup>[1]</sup> |
| [GoogleMock](https://github.com/google/googletest/tree/master/googlemock) | ✅ | ✅ | ✅ | ✅ | ❌ | ❌ | ❌ | ❌ | ❌ | ❌<sup>[2]</sup> |
| [mockitopp](https://github.com/tpounds/mockitopp) | ✅ | ✅ | ❌ | ✅ | ❌ | ❌ | ❌ | ❌ | ❌ | ❌<sup>[1]</sup> |
| [C-Mock](https://github.com/hjagodzinski/C-Mock) | ✅ | ❌ | ❌ | ✅ | ✅ | ✅ | ✅ | ❌ | ❌ | ❌<sup>[1]</sup> |
| [CppFreeMock](https://github.com/gzc9047/CppFreeMock) | ✅ | ❌ | ❌ | ✅ | ✅ | ✅ | ✅ | ✅ | ✅ | ❌<sup>[1]</sup> |

- <sup>[0]</sup> Requires IoC interfaces and overriding virtual methods in a derived class.
- <sup>[1]</sup> Requires pure-virtual interfaces; does not support hybrid classes.
- <sup>[2]</sup> Requires IoC injection and a derived mock class mirroring the target signature.

### Comparison with Binary-Hook Libraries

| Library | Jump-Safe Short Patch | Multi-Arch (ARM64/RISC-V/LoongArch/MIPS) | `this` Visible on Windows | Notes |
| :--- | :---: | :---: | :---: | :--- |
| **[EMOCK](https://github.com/ez8-co/emock)** | ✅ | ✅ | ✅ | 4/5 B short jump + W^X trampoline + ILT tracing |
| [mockcpp](https://github.com/sinojelly/mockcpp) | ❌ | ❌ | ❌ | 14 B long jump on x64 |
| [CppFreeMock](https://github.com/gzc9047/CppFreeMock) | ❌ | ❌ | ❌ | 14 B long jump on x64 |

## Full DSL Cheat Sheet

- **Interactive Documentation Site: [https://emock-docs.vercel.app](https://emock-docs.vercel.app)**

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

## Roadmap

- Pure DWARF `.debug_info` fallback for stripped Linux binaries without `.symtab`

## Known Limitations

- **Valgrind**: Pass `--smc-check=all` so Valgrind detects dynamically patched machine code; raw syscall wrappers (e.g. `gettimeofday`) may still be intercepted by Valgrind itself.
- **Inlined Functions**: Compiler-inlined functions have no runtime `CALL` target; compile test targets with `-fno-inline` (GCC/Clang) or `/Ob0` (MSVC).

## Acknowledgments

- Evolved from `mockcpp` — gratitude to [Darwin Yuan](https://github.com/godsme) and [Chen Guodong](https://github.com/sinojelly).

## Citation

If you use EMOCK in your research or engineering work, please cite our technical preprint:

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
