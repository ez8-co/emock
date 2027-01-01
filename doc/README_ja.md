<p align="center">
  <a href="../README.md">English</a> ·
  <a href="../README_zh.md">简体中文</a> ·
  <b>日本語</b> ·
  <a href="./README_ko.md">한국어</a> ·
  <a href="./README_de.md">Deutsch</a> ·
  <a href="./README_fr.md">Français</a> ·
  <a href="./README_es.md">Español</a>
</p>

<p align="center">
  <img src="./logo.png" alt="EMOCK Logo" width="440" />
</p>

<h3 align="center">1行マクロで非侵襲的にあらゆるC/C++関数をモック · 4/5バイト短距離トランポリン · 外部依存ゼロ</h3>

<p align="center">
  <a href="https://github.com/ez8-co/emock/blob/master/LICENSE"><img src="https://img.shields.io/badge/license-Apache%202.0-brightgreen.svg?style=flat" alt="license" /></a>
  <a href="https://github.com/ez8-co/emock/actions/workflows/ci.yml"><img src="https://img.shields.io/badge/CI-8%2F8%20Archs%20Passing-2ea44f?style=flat" alt="CI" /></a>
  <a href="https://emock-docs.vercel.app"><img src="https://img.shields.io/badge/docs-emock--docs.vercel.app-2563eb.svg?style=flat" alt="Docs" /></a>
  <a href="https://doi.org/10.5281/zenodo.25835169"><img src="https://img.shields.io/badge/DOI-10.5281%2Fzenodo.25835169-059669.svg?style=flat" alt="Zenodo DOI" /></a>
</p>

---

**EMOCK** は `mockcpp` から進化した、外部依存ゼロ・非侵襲型のモダンな C/C++ モックフレームワークです。プロダクションコードの変更や IoC インターフェースの導入なしに、`EMOCK(...)` マクロ1つでグローバル関数、C API、可変長引数関数、テンプレート関数、静的メソッド、通常メンバ関数、仮想関数、オーバーロード関数、さらにシンボル名指定によるプライベート関数までモックできます。

## 主な特徴

- **マルチアーキテクチャ完全対応**：**x86 / x86_64**、**ARM64（Apple Silicon / Linux）**、**ARM32（ARM / Thumb-2）**、**RISC-V（RV64 / RV32）**、**LoongArch（LA64 / LA32）**、**MIPS（MIPS64 / MIPS32）** に対応し、W^X 準拠のトランポリンページを使用。
- **4/5 バイト短距離ジャンプ**：関数先頭への上書きを x86_64 で 5 バイト（従来は 14 バイト）、ARM64 / RISC-V / LoongArch で 4 バイトに抑え、隣接する短い関数の破壊を防止。
- **MSVC インクリメンタルリンク（ILT）対応**：x86/x64 で `E9`/`EB` ジャンプサンクを自動追跡し、5 バイト ILT テーブルの上書きを回避。
- **C++17+ `noexcept` 対応**：自由関数（可変長含む）、メンバ関数、`const` メンバ関数の `noexcept` 指定を完全サポート。
- **宣言不要のリフレクションモック**：`EMOCK("{int}c_func")` のようにシンボル名で `extern "C"` や非公開関数をモック可能（ELF `SHT_SYMTAB` + `SHT_DYNSYM`、Mach-O、Windows PDB 対応）。
- **遅延スタックトレース `.caller(...)`**：呼び出し元関数名やワイルドカード（`"Class::*"`）で期待値を分岐。Android / musl 環境では `_Unwind_Backtrace` に自動フォールバック。
- **自動診断と `[Auto-Fix]` ヒント**：暗黙の `this` 漏れや `eq(const char*)` のポインタ比較ミスを自動検出して修正案を提示。

## 対応プラットフォーム・CPU アーキテクチャ

| アーキテクチャ | 短距離ジャンプ | 長距離ジャンプ / トランポリン | 対応 OS | CI 検証 |
| :--- | :---: | :---: | :--- | :---: |
| **x86_64** | 5 B (`E9 rel32`, ±2 GiB) | 14 B (`FF 25 [rip+0]`) | Linux, macOS, Windows | ✅ ネイティブ |
| **x86 (i386)** | 5 B (`E9 rel32`) | 5 B + `__thiscall` トランポリン | Linux, Windows | ✅ 対応 |
| **ARM64 (AArch64)** | 4 B (`B imm26`, ±128 MiB) | 16 B (`LDR x16, #8; BR x16`) | macOS (Apple Silicon), Linux, Android, Windows | ✅ ネイティブ (macOS & Linux) |
| **ARM32 (ARM / Thumb-2)** | — | 8 B ARM / 8–10 B Thumb-2 | Linux, Android | ✅ QEMU (`qemu-arm`) |
| **RISC-V (RV64 / RV32)** | 4 B (`JAL x0`, ±1 MiB) | 20 B RV64 / 16 B RV32 | Linux | ✅ QEMU (`qemu-riscv64`) |
| **LoongArch (LA64 / LA32)** | 4 B (`B offs26`, ±128 MiB) | 20 B LA64 / 12 B LA32 | Linux | ✅ 対応 |
| **MIPS (MIPS64 / MIPS32)** | — | 32 B MIPS64 / 16 B MIPS32 (`$t9` PIC) | Linux | ✅ QEMU (`qemu-mips64el`) |

## クイックスタート

```bash
git clone https://github.com/ez8-co/emock.git
cmake -S emock -B emock/build -DCMAKE_BUILD_TYPE=Release -DEMOCK_BUILD_TESTS=ON
cmake --build emock/build --config Release --parallel
ctest --test-dir emock/build -C Release --output-on-failure
```

### 基本的な使い方

```cpp
#include <emock/emock.hpp>

int foobar(int x) { return x; }

// グローバル関数のモック
EMOCK(foobar).expects(once()).with(any()).will(returnValue(1));
ASSERT_EQ(foobar(0), 1);

// メンバ関数・仮想関数（第1引数は暗黙の this ポインタ）
void EMOCK_API mock_bar(Foo* self, int x) { /* ... */ }
EMOCK(&Foo::bar).stubs().will(invoke(mock_bar));

// 呼び出し元による分岐 (.caller)
EMOCK(low_level_io).expects(once()).caller("DemoService::*").will(returnValue(222));

emock::verify();
emock::reset();
```

## ドキュメント・詳細

- **オンラインドキュメント（英語 / 中国語）：[https://emock-docs.vercel.app](https://emock-docs.vercel.app)**
- **完全版英語 README：[../README.md](../README.md)**
- **ライセンス**：Apache-2.0
