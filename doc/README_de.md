<p align="center">
  <a href="../README.md">English</a> ·
  <a href="../README_zh.md">简体中文</a> ·
  <a href="./README_ja.md">日本語</a> ·
  <a href="./README_ko.md">한국어</a> ·
  <b>Deutsch</b> ·
  <a href="./README_fr.md">Français</a> ·
  <a href="./README_es.md">Español</a>
</p>

<p align="center">
  <img src="./logo.png" alt="EMOCK Logo" width="440" />
</p>

<h3 align="center">Nicht-invasives C/C++-Mocking mit einem Makro · 4/5-Byte-Trampoline · Keine Abhängigkeiten</h3>

<p align="center">
  <a href="https://github.com/ez8-co/emock/blob/master/LICENSE"><img src="https://img.shields.io/badge/license-Apache%202.0-brightgreen.svg?style=flat" alt="license" /></a>
  <a href="https://github.com/ez8-co/emock/actions/workflows/ci.yml"><img src="https://img.shields.io/badge/CI-8%2F8%20Archs%20Passing-2ea44f?style=flat" alt="CI" /></a>
  <a href="https://emock-docs.vercel.app"><img src="https://img.shields.io/badge/docs-emock--docs.vercel.app-2563eb.svg?style=flat" alt="Docs" /></a>
  <a href="https://doi.org/10.5281/zenodo.25835169"><img src="https://img.shields.io/badge/DOI-10.5281%2Fzenodo.25835169-059669.svg?style=flat" alt="Zenodo DOI" /></a>
</p>

---

**EMOCK** ist ein modernes, abhängigkeitsfreies und nicht-invasives C/C++-Mocking-Framework (weiterentwickelt aus `mockcpp`). Mit einem einzigen `EMOCK(...)`-Makro lassen sich globale C-Funktionen, variadische Funktionen, Templates, statische, reguläre, virtuelle, überladene und private Methoden mocken — **ohne den Produktionscode zu ändern oder IoC-Interfaces einzuführen**.

## Highlights

- **Multi-Architektur-Unterstützung**: Natives Patching und W^X-konforme Trampolin-Seiten für **x86 / x86_64**, **ARM64 (Apple Silicon & Linux)**, **ARM32 (ARM & Thumb-2)**, **RISC-V (RV64 & RV32)**, **LoongArch (LA64 & LA32)** sowie **MIPS (MIPS64 & MIPS32)**.
- **4/5-Byte-Kurzsprung-Trampoline**: Überschreibt nur 5 Bytes auf x86_64 (statt 14 Bytes) bzw. 4 Bytes auf ARM64/RISC-V/LoongArch und verhindert so das Überschreiben benachbarter kurzer Funktionen.
- **MSVC Incremental Linking (ILT) sicher**: Verfolgt `E9`/`EB`-Sprungketten auf x86/x64 automatisch, sodass benachbarte 5-Byte-ILT-Stubs unbeschädigt bleiben.
- **C++17+ `noexcept`**: Vollständige Unterstützung für freie, variadische, reguläre und `const`-Memberfunktionen mit `noexcept`.
- **Symbol-Reflection-Mocking**: Mocken von `extern "C"`- und privaten Funktionen anhand der Symbolsignatur (`EMOCK("{int}c_func")`) via ELF (`SHT_SYMTAB`/`SHT_DYNSYM`), Mach-O und Windows PDB.
- **Lazy `.caller(...)`-Matching**: Null Overhead bei Nichtnutzung, Return-Address-Caching, Wildcards (`"Class::*"`) und `_Unwind_Backtrace`-Fallback für Android/musl.
- **Automatische `[Auto-Fix]`-Diagnose**: Erkennt fehlende implizite `this`-Parameter, `eq(const char*)`-Zeigervergleiche und `.caller()`-Abweichungen automatisch.

## Unterstützte Plattformen & CPU-Architekturen

| Architektur | Kurzsprung | Langsprung / Trampolin | Betriebssysteme | CI-Verifiziert |
| :--- | :---: | :---: | :--- | :---: |
| **x86_64** | 5 B (`E9 rel32`, ±2 GiB) | 14 B (`FF 25 [rip+0]`) | Linux, macOS, Windows | ✅ Nativ |
| **x86 (i386)** | 5 B (`E9 rel32`) | 5 B + `__thiscall`-Trampolin | Linux, Windows | ✅ Unterstützt |
| **ARM64 (AArch64)** | 4 B (`B imm26`, ±128 MiB) | 16 B (`LDR x16, #8; BR x16`) | macOS (Apple Silicon), Linux, Android, Windows | ✅ Nativ (macOS & Linux) |
| **ARM32 (ARM / Thumb-2)** | — | 8 B ARM / 8–10 B Thumb-2 | Linux, Android | ✅ QEMU (`qemu-arm`) |
| **RISC-V (RV64 / RV32)** | 4 B (`JAL x0`, ±1 MiB) | 20 B RV64 / 16 B RV32 | Linux | ✅ QEMU (`qemu-riscv64`) |
| **LoongArch (LA64 / LA32)** | 4 B (`B offs26`, ±128 MiB) | 20 B LA64 / 12 B LA32 | Linux | ✅ Unterstützt |
| **MIPS (MIPS64 / MIPS32)** | — | 32 B MIPS64 / 16 B MIPS32 (`$t9` PIC) | Linux | ✅ QEMU (`qemu-mips64el`) |

## Schnellstart

```bash
git clone https://github.com/ez8-co/emock.git
cmake -S emock -B emock/build -DCMAKE_BUILD_TYPE=Release -DEMOCK_BUILD_TESTS=ON
cmake --build emock/build --config Release --parallel
ctest --test-dir emock/build -C Release --output-on-failure
```

### Beispiel

```cpp
#include <emock/emock.hpp>

int foobar(int x) { return x; }

EMOCK(foobar).expects(once()).with(any()).will(returnValue(1));
ASSERT_EQ(foobar(0), 1);

// Nicht-statische Memberfunktion (erstes Argument ist der `this`-Zeiger)
void EMOCK_API mock_bar(Foo* self, int x) { /* ... */ }
EMOCK(&Foo::bar).stubs().will(invoke(mock_bar));

EMOCK(low_level_io).expects(once()).caller("DemoService::*").will(returnValue(222));

emock::verify();
emock::reset();
```

## Dokumentation & Links

- **Online-Dokumentation: [https://emock-docs.vercel.app](https://emock-docs.vercel.app)**
- **Vollständige englische README: [../README.md](../README.md)**
- **Lizenz**: Apache-2.0
