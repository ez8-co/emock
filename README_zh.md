<p align="center">
  <a href="./README.md">English</a> ·
  <b>简体中文</b> ·
  <a href="./doc/README_ja.md">日本語</a> ·
  <a href="./doc/README_ko.md">한국어</a> ·
  <a href="./doc/README_de.md">Deutsch</a> ·
  <a href="./doc/README_fr.md">Français</a> ·
  <a href="./doc/README_es.md">Español</a>
</p>

<p align="center">
  <img src="./doc/logo.png" alt="EMOCK Logo" width="440" />
</p>

<h3 align="center">一行宏非侵入式 Mock 任意 C/C++ 函数 · 4/5 字节短跳板 · 全架构 · 零外部依赖</h3>

<p align="center">
  <a href="https://github.com/ez8-co/emock/blob/master/LICENSE"><img src="https://img.shields.io/badge/license-Apache%202.0-brightgreen.svg?style=flat" alt="license" /></a>
  <a href="https://github.com/ez8-co/emock/actions/workflows/ci.yml"><img src="https://img.shields.io/badge/CI-8%2F8%20Archs%20Passing-2ea44f?style=flat" alt="CI" /></a>
  <a href="https://emock-docs.vercel.app"><img src="https://img.shields.io/badge/docs-emock--docs.vercel.app-2563eb.svg?style=flat" alt="Docs" /></a>
  <a href="https://doi.org/10.5281/zenodo.25835169"><img src="https://img.shields.io/badge/DOI-10.5281%2Fzenodo.25835169-059669.svg?style=flat" alt="Zenodo DOI" /></a>
</p>

<p align="center">
  <a href="https://emock-docs.vercel.app"><b>📖 在线文档站</b></a> ·
  <a href="./SKILL.md"><b>🤖 Coding-Agent Skill</b></a> ·
  <a href="#完整-dsl-语法速览"><b>⚡ DSL 语法速览</b></a> ·
  <a href="https://doi.org/10.5281/zenodo.25835169"><b>📄 技术论文</b></a>
</p>

---

**EMOCK** 是基于 `mockcpp` 核心演进的新一代零依赖、非侵入式 C/C++ 跨平台 Mock 框架。无需修改业务代码或引入 IoC 虚接口，只需一个 `EMOCK(...)` 宏，即可 Mock 全局函数、C API、变参函数、模板函数、静态成员函数、普通成员函数、虚函数、重载函数以及按符号名匹配的私有函数。

## 核心特性

- **全主流 CPU 架构支持**：原生指令编码 + W^X 安全跳板页，完整支持 **x86 / x86_64**、**ARM64（Apple Silicon / Linux）**、**ARM32（ARM / Thumb-2）**、**RISC-V（RV64 / RV32）**、**LoongArch（LA64 / LA32）**、**MIPS（MIPS64 / MIPS32）**。
- **4/5 字节短跳板机制**：在目标函数附近申请可执行跳板页，x86_64 入口仅覆写 5 字节（传统方案为 14 字节），ARM64 / RISC-V / LoongArch 仅覆写 4 字节，彻底避免踩坏相邻短函数。
- **Windows 增量链接（ILT）安全追踪**：在 x86/x64 下自动跟随 `E9`/`EB` 跳转链，避免 MSVC Debug 增量链接下破坏相邻 5 字节跳转表存根。
- **C++17+ `noexcept` 函数支持**：完整支持自由函数（含变参）、普通成员函数与 `const` 成员函数的 `noexcept` 异常约束。
- **无声明反射式符号 Mock**：支持 `extern "C"` 及私有/内部函数按签名 Mock（`EMOCK("{int}c_func")`），覆盖 ELF `SHT_SYMTAB` + `SHT_DYNSYM`、Mach-O `LC_SYMTAB` 与 Windows DbgHelp PDB。
- **惰性栈回溯 `.caller(...)` 匹配**：零常态开销 + 返回地址缓存，支持精确与通配符（`"Class::*"`）匹配，并为 Android / musl 提供 `_Unwind_Backtrace` 兼容。
- **约束失败自动定位与 `[Auto-Fix]` 提示**：自动识别成员函数漏写 `this`、`eq(const char*)` 误比指针地址（提示 `smirror`）及 `.caller()` 失配原因。
- **开箱集成 GoogleTest & CTest**：配置 `-DEMOCK_BUILD_TESTS=ON` 即可自动拉取 GoogleTest 并接入 CTest（同时支持 `STDEXCEPT`、`gtest`、`cpputest`、`cppunit`）。

## 支持的平台与 CPU 架构

| 架构 | 短跳指令 | 长跳 / 跳板指令 | 操作系统 | CI 验证状态 |
| :--- | :---: | :---: | :--- | :---: |
| **x86_64** | 5 B (`E9 rel32`, ±2 GiB) | 14 B (`FF 25 [rip+0]`) | Linux, macOS, Windows | ✅ 原生真机 |
| **x86 (i386)** | 5 B (`E9 rel32`) | 5 B + `__thiscall` 跳板 | Linux, Windows | ✅ 已支持 |
| **ARM64 (AArch64)** | 4 B (`B imm26`, ±128 MiB) | 16 B (`LDR x16, #8; BR x16`) | macOS (Apple Silicon), Linux, Android, Windows | ✅ 原生真机 (macOS & Linux) |
| **ARM32 (ARM / Thumb-2)** | — | 8 B ARM / 8–10 B Thumb-2 | Linux, Android | ✅ QEMU (`qemu-arm`) |
| **RISC-V (RV64 / RV32)** | 4 B (`JAL x0`, ±1 MiB) | 20 B RV64 / 16 B RV32 | Linux | ✅ QEMU (`qemu-riscv64`) |
| **LoongArch (LA64 / LA32)** | 4 B (`B offs26`, ±128 MiB) | 20 B LA64 / 12 B LA32（纯指令） | Linux | ✅ 已支持 |
| **MIPS (MIPS64 / MIPS32)** | — | 32 B MIPS64 / 16 B MIPS32 (`$t9` PIC) | Linux | ✅ QEMU (`qemu-mips64el`) |

## 快速开始

### 编译并运行单元测试（CMake）

```bash
git clone https://github.com/ez8-co/emock.git
cmake -S emock -B emock/build -DCMAKE_BUILD_TYPE=Release -DEMOCK_BUILD_TESTS=ON
cmake --build emock/build --config Release --parallel
ctest --test-dir emock/build -C Release --output-on-failure
```

### 接入 CMake 测试工程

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

## 快速示例

### 全局与 C 函数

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

### 成员函数、虚函数与静态函数

```cpp
class Foo {
public:
    void bar1(int);
    virtual void bar2(double);
    static int bar3();
};

// 非静态成员函数的第 1 个参数为隐式 this 指针
void EMOCK_API mock_bar1(Foo* self, int x) { /* ... */ }
void EMOCK_API mock_bar2(Foo* self, double d) { /* ... */ }

EMOCK(&Foo::bar1).stubs().will(invoke(mock_bar1));
EMOCK(&Foo::bar2).stubs().will(invoke(mock_bar2)); // 虚函数无需 IoC 改造
EMOCK(Foo::bar3).stubs().will(returnValue(1));     // 静态函数无 this 指针
```

### 重载函数与重载成员函数

```cpp
EMOCK((int (*)(int))foobar).stubs().will(returnValue(1));
EMOCK(static_cast<double (*)(double)>(foobar)).stubs().will(returnValue(1.0));

EMOCK((void (Foo::*)(int))&Foo::bar).expects(once());
EMOCK(static_cast<void (Foo::*)(double)>(&Foo::bar)).expects(never());
```

### 链式打桩与惰性 `.caller(...)` 匹配

```cpp
// 连续调用依次执行不同桩函数
EMOCK(fetch_status)
    .stubs()
    .will(invoke(first_stub))
    .then(invoke(second_stub));

// 按直接调用方区分同一函数的不同行为
EMOCK(low_level_io).expects(once()).caller("auth_caller").will(returnValue(111));
EMOCK(low_level_io).expects(once()).caller("DemoService::*").will(returnValue(222));
```

### 反射式符号签名 Mock

```cpp
EMOCK("{int}c_helper_func").expects(once()).will(returnValue(42));
EMOCK("!{int}*::foo::bar(double)@x??").stubs().will(returnValue(1));
```

语法规范：`[[__cdecl|__stdcall|__thiscall]#]|[!] [{<return_type>}] [<namespace>::] [<class>::] <function> [(<argument_list>)] [@<library>]`
- 支持 `*` / `?` 通配符；`!` 为 `EMOCK_API` 缩写；`@` 后可过滤动态库/模块名。

## 特性矩阵

| 库 | Linux | Windows | macOS | 虚函数 | 普通成员 | 静态 | 全局 | 变参 | 模板 | 无需改造 |
| :--- | :---: | :---: | :---: | :---: | :---: | :---: | :---: | :---: | :---: | :---: |
| **[EMOCK](https://github.com/ez8-co/emock)** | ✅ | ✅ | ✅ | ✅ | ✅ | ✅ | ✅ | ✅ | ✅ | ✅ |
| [CppUMock](https://github.com/cpputest/cpputest) | ✅ | ✅ | ❌ | ✅ | ❌ | ✅ | ✅ | ✅ | ✅ | ❌<sup>[0]</sup> |
| [mockcpp](https://github.com/sinojelly/mockcpp) | ✅ | ✅ | ❌ | ✅ | ❌ | ✅ | ✅ | ❌ | ✅ | ❌<sup>[1]</sup> |
| [GoogleMock](https://github.com/google/googletest/tree/master/googlemock) | ✅ | ✅ | ✅ | ✅ | ❌ | ❌ | ❌ | ❌ | ❌ | ❌<sup>[2]</sup> |
| [mockitopp](https://github.com/tpounds/mockitopp) | ✅ | ✅ | ❌ | ✅ | ❌ | ❌ | ❌ | ❌ | ❌ | ❌<sup>[1]</sup> |
| [C-Mock](https://github.com/hjagodzinski/C-Mock) | ✅ | ❌ | ❌ | ✅ | ✅ | ✅ | ✅ | ❌ | ❌ | ❌<sup>[1]</sup> |
| [CppFreeMock](https://github.com/gzc9047/CppFreeMock) | ✅ | ❌ | ❌ | ✅ | ✅ | ✅ | ✅ | ✅ | ✅ | ❌<sup>[1]</sup> |

- <sup>[0]</sup> 需要 IoC 接口并派生覆写虚函数。
- <sup>[1]</sup> 需要纯虚接口，不支持混合类。
- <sup>[2]</sup> 需要 IoC 注入并声明派生 Mock 类。

### 与同类 API Hook 库对比

| 库 | 短跳安全 | 多架构（ARM64/RISC-V/LoongArch/MIPS） | Windows `this` 指针可见 | 备注 |
| :--- | :---: | :---: | :---: | :--- |
| **[EMOCK](https://github.com/ez8-co/emock)** | ✅ | ✅ | ✅ | 4/5 字节短跳 + W^X 跳板 + ILT 追踪 |
| [mockcpp](https://github.com/sinojelly/mockcpp) | ❌ | ❌ | ❌ | x64 直接覆写 14 字节长跳 |
| [CppFreeMock](https://github.com/gzc9047/CppFreeMock) | ❌ | ❌ | ❌ | x64 直接覆写 14 字节长跳 |

## 完整 DSL 语法速览

- **在线文档站（支持英文/中文切换）：[https://emock-docs.vercel.app](https://emock-docs.vercel.app)**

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

emock::verify(); // 校验期望（兼容 GlobalMockObject::verify()）
emock::reset();  // 还原原函数（兼容 GlobalMockObject::reset()）
```

## 路线图

- Linux 无 `.symtab` 场景下的纯 DWARF `.debug_info` 符号回退解析

## 已知限制

- **Valgrind**：需添加 `--smc-check=all` 以检测动态修改的机器码；部分系统调用包装函数（如 `gettimeofday`）可能被 Valgrind 自身接管。
- **内联函数**：一旦被编译器内联，运行时不再存在函数入口调用；请在测试构建中开启 `-fno-inline`（GCC/Clang）或 `/Ob0`（MSVC）。

## 致谢

- EMOCK 基于 `mockcpp` 演进，向原作者 [Darwin Yuan](https://github.com/godsme) 与 [Chen Guodong](https://github.com/sinojelly) 致敬。

## 引用 (Citation)

如果您在研究或工程实践中使用了 EMOCK，欢迎引用我们的技术论文：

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
