<p align="right"><a href="./README_en.md">English README</a> · <a href="https://emock-docs.vercel.app">Online Docs (EN / 中文)</a></p>

<p align="center">
  <img src="./doc/logo.svg" alt="EMOCK Logo" width="520" />
</p>

<h3 align="center">一行宏非侵入式 Mock 任意 C/C++ 函数 · 5 字节 x64 短跳板 · 零外部依赖</h3>

<p align="center">
  <a href="https://github.com/ez8-co/emock/blob/master/LICENSE"><img src="https://img.shields.io/badge/license-Apache%202-brightgreen.svg?style=flat" alt="license" /></a>
  <a href="https://github.com/ez8-co/emock/actions/workflows/ci.yml"><img src="https://github.com/ez8-co/emock/actions/workflows/ci.yml/badge.svg" alt="CI" /></a>
  <a href="https://emock-docs.vercel.app"><img src="https://img.shields.io/badge/docs-emock--docs.vercel.app-2563eb.svg?style=flat" alt="Docs" /></a>
  <a href="https://doi.org/10.5281/zenodo.25835169"><img src="https://img.shields.io/badge/DOI-10.5281%2Fzenodo.25835169-059669.svg?style=flat" alt="Zenodo DOI" /></a>
</p>

<p align="center">
  <a href="https://emock-docs.vercel.app"><b>📖 文档主页</b></a> ·
  <a href="./SKILL.md"><b>🤖 Coding-Agent Skill</b></a> ·
  <a href="#使用手册"><b>⚡ DSL 语法速览</b></a> ·
  <a href="https://doi.org/10.5281/zenodo.25835169"><b>📄 技术论文</b></a>
</p>

---

- EMOCK是基于mockcpp核心改进的下一代C/C++跨平台mock库
  - **【使用简单】** 学习成本低，仅一个宏
  - **【没有依赖】** 除了STL和系统库函数
  - **【跨平台】**   支持主流32/64位系统（\*nix、Windows、MacOS）
  - **【完全支持】** 支持mock所有类型的函数
  - **【非侵入设计】** 不需要调整任何待测代码

## 最新支持

- :rocket: **C++17+ `noexcept` 函数支持**：完整支持自由函数（含变参）、普通成员函数与 `const` 成员函数的 `noexcept` 异常约束
- :cow: **反射式符号 Mock 增强**：支持 `extern "C"` 函数无声明 Mock（`EMOCK("{int}c_func")`）与 Linux ELF `SHT_SYMTAB` + `SHT_DYNSYM`（静态内部函数及 stripped `.so`）
- :mag: **约束失败自动定位与 `[Auto-Fix]` 修正提示**：自动识别非静态成员漏写 `this`（提示 `.with(any(), ...)`）、`eq(const char*)` 误比指针地址（提示 `smirror`）及 `.caller()` 失配原因
- :white_check_mark: **默认单测框架升级为 GoogleTest**：CMake `-DEMOCK_BUILD_TESTS=ON` 自动通过 `FetchContent` 拉取 GTest 并接入 CTest
- :zap: **惰性栈回溯 `.caller(...)` 匹配**：零常态开销 + 返回地址缓存，支持 `.caller("func")` / `.caller("Class::method")` / `.caller("Class::*")`
- :sparkles: **简洁生命周期接口**：新增 `emock::verify()` / `emock::reset()`（100% 兼容旧版 `GlobalMockObject::verify()` / `reset()`）
- 统一的`EMOCK`宏（测试虚函数，不再需要用户添加控制反转支持）
- 支持mock可变参数函数，例如：`int test(int a, ...)`
- 支持mock重载的成员函数（Windows系统）
- 解决老的获取成员函数方法会有警告问题（Linux系统）
- 使用蹦床使得this指针可见（Windows系统）
- :clap: 使用短跳+蹦床的方法解决x64下非期望覆盖较小函数的问题

## 路线图
- Apple Silicon / Linux ARM64 16 字节跳板指令编码支持
- Linux 无 `.symtab` 场景下的纯 DWARF `.debug_info` 符号回退解析

## 特性矩阵

#### 下面是和一些主流mock库的对比（如有错误，不吝指正）

<table style="text-align: center">
   <tr>
      <td></td>
      <td colspan="3">平台</td>
      <td colspan="3">成员函数</td>
      <td colspan="3">普通函数</td>
      <td>杂项</td>
   </tr>
   <tr>
      <td>库</td>
      <td>Linux</td>
      <td>Win</td>
      <td>Mac</td>
      <td>虚函数</td>
      <td>普通</td>
      <td>静态</td>
      <td>全局</td>
      <td>变参</td>
      <td>模板</td>
      <td>无需修改</td>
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

- 注:
  - <sup>[0]</sup>: 需要IoC接口，派生并实现待测类的虚成员函数
  - <sup>[1]</sup>: 需要定义接口（只有纯虚成员函数），不支持混合类（同时包含虚成员函数和普通成员函数的类）
  - <sup>[2]</sup>: 需要IoC接口，需要声明含有待测虚成员函数的派生类（相同参数列表和返回类型） 
  - <sup>[0]</sup><sup>[1]</sup><sup>[2]</sup>: 无法测试类内嵌对象或者引用

#### 与使用API HOOK技术的库对比

<table style="text-align: center">
   <tr>
      <td>库</td>
      <td>跳转安全</td>
      <td>this指针可见[Windows]</td>
      <td>备注</td>
   </tr>
   <tr>
      <td><a href="https://github.com/ez8-co/emock"><strong>EMOCK</strong></a></td>
      <td>:white_check_mark:</td>
      <td>:white_check_mark:</td>
      <td>使用蹦床将远跳变为短跳</td>
   </tr>
   <tr>
      <td><a href="https://github.com/sinojelly/mockcpp">mockcpp</a></td>
      <td>:x:</td>
      <td>:x:</td>
      <td>x64下直接使用14字节的远跳</td>
   </tr>
   <tr>
      <td><a href="https://github.com/gzc9047/CppFreeMock">CppFreeMock</a></td>
      <td>:x:</td>
      <td>:x:</td>
      <td>x64下直接使用14字节的远跳</td>
   </tr>
</table>

- EMOCK理论上也支持UNIX, Android和iOS等\*nix系统，但可能需要少量改动

## 快速概览

#### 全局函数

  ```cpp
      // 待测函数
      int foobar(int x) {
          return x;
      }

      // 测试时，像下面这样就可以mock
      EMOCK(foobar)
          .stubs()
          .with(any()) // 约束匹配任意输入
          .will(returnValue(1)); // 调用时返回1

      // 调用会返回1
      ASSERT_EQ(foobar(0), 1);
  ```

#### 成员函数

  ```cpp
      // 待测成员函数
      class Foo
      {
      public:
          void bar1(int);
          virtual void bar2(double);
          static int bar3();
      };

      ////////////////////////////////////

      // 指定调用的mock函数
      void EMOCK_API mock_bar1(Foo* obj, int) {
          // ...
      }
      void EMOCK_API mock_bar2(Foo* obj, double) {
          // ...
      }

      // 测试时，像下面这样就可以mock
      EMOCK(&Foo::bar1)
          .stubs()
          .will(invoke(mock_bar1)); // 指定调用自定义的函数而不是指定返回值
      EMOCK(&Foo::bar2) // 虚成员函数并不特别
          .stubs()
          .will(invoke(mock_bar2));
      EMOCK(Foo::bar3) // 静态函数类似全局函数，不需要&
          .stubs()
          .will(returnValue(1));
  ```

#### 重载函数

  ```cpp
      // 待测重载函数
      int foobar(int x) {
          return x;
      }
      double foobar(double x) {
          return x;
      }

      // 重载函数，像下面这样就可以mock
      EMOCK((int (*)(int))foobar)
          .stubs()
          .will(returnValue(1));
      EMOCK(static_cast<double (*)(double)>(foobar))
          .stubs()
          .will(returnValue(1.0));

      // 待测重载成员函数
      class Foo
      {
      public:
          void bar(int);
          void bar(double);
      };

      // 重载的成员函数，像下面这样就可以mock
      EMOCK((void (Foo::*)(int))&Foo::bar)
          .expects(once()); // 只会调用一次
      EMOCK(static_cast<void (Foo::*)(double)>(&Foo::bar))
          .expects(never()); // 不会被调用
  ```

## 实验功能（根据函数签名式mock）

   ```cpp
      EMOCK("foo::bar")
          .stubs()
          .will(returnValue(1));
   ```

   - 设计参考 [MSDN - SymEnumSymbols](https://docs.microsoft.com/zh-cn/windows/win32/api/dbghelp/nf-dbghelp-symenumsymbols?redirectedfrom=MSDN)

   - 使用规范：`[[__cdecl|__stdcall|__thiscall]#]|[!] [{<return_type>}] [<namespace>::] [<class>::] <function> [(<argument_list>)] [@<library>]`

   - 支持通配符，`*` 代表任意数量个字符，`?` 代表单个字符
   
   - `@` 后面为库名，`#` 前为调用约定，其中用`!`是`__stdcall#`的缩写， `{int}`代表返回值类型为`int`

   - 例如：`!{int}*::foo::bar(double)@x??`代表返回值为`int`类型，调用约定为`__stdcall`的方法`foo::bar`，命名空间任意匹配，库名`x??`代表`x`开头，且为三个字符

## 使用手册

- **在线文档站（推荐，支持中英文切换）：[https://emock-docs.vercel.app](https://emock-docs.vercel.app)**

#### 完整 DSL 语法速览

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

## 衷心感谢

- EMOCK是基于mockcpp完善而来的
- 向mockcpp的作者和主要贡献者致敬:
  - [Darwin Yuan: darwin.yuan@gmail.com](https://github.com/godsme)
  - [Chen Guodong: sinojelly@gmail.com](https://github.com/sinojelly)
- 最原始版本从[mockcpp@bitbucket](https://bitbucket.org/godsme/mockcpp)导入

## 已知问题

- 和`valgrind`一起使用
  - 请添加`--smc-check=all`选项禁用缓存来防止动态修改机器码（API HOOK技术）部分失效导致不可预期的错误
  - 因为`valgrind`的特殊处理，暂时无法mock系统调用相关函数 （例如 `gettimeofday`）

## 写在最后

- 欢迎使用EMOCK，并期待您的反馈！[创建issues](https://github.com/ez8-co/emock/issues/new)

## 请我喝一杯咖啡

<table style="text-align: center">
   <tr>
      <td width="33%">支付宝</td>
      <td width="33%">微信</td>
      <td width="33%">PayPal</td>
   </tr>
   <tr>
      <td><a href="HTTPS://QR.ALIPAY.COM/FKX02095IUNLWM3PSPWD5A"><img src="https://img.shields.io/badge/donate-alipay-blue.svg" /></a></td>
      <td><a href="http://ez8.co/wxpay.jpg"><img src="https://img.shields.io/badge/donate-wechat_pay-brightgreen.svg" /></a></td>
      <td><a href="http://www.paypal.me/orcazhang"><img src="https://img.shields.io/badge/donate-paypal-yellow.svg" /></a></td>
   </tr>
   <tr>
      <td><a href="HTTPS://QR.ALIPAY.COM/FKX02095IUNLWM3PSPWD5A"><img src="http://ez8.co/alipay.jpg" alt="支付宝二维码" align=center /></a></td>
      <td><a href="http://ez8.co/wxpay.jpg"><img src="http://ez8.co/wxpay.jpg" alt="微信二维码" align=center /></td>
      <td><a href="http://www.paypal.me/orcazhang"><img src="http://ez8.co/paypal.png" alt="PayPal二维码" align=center /></a></td>
   </tr>
</table>
