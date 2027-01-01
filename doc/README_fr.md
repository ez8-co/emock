<p align="center">
  <a href="../README.md">English</a> ·
  <a href="../README_zh.md">简体中文</a> ·
  <a href="./README_ja.md">日本語</a> ·
  <a href="./README_ko.md">한국어</a> ·
  <a href="./README_de.md">Deutsch</a> ·
  <b>Français</b> ·
  <a href="./README_es.md">Español</a>
</p>

<p align="center">
  <img src="./logo.png" alt="EMOCK Logo" width="440" />
</p>

<h3 align="center">Mocking C/C++ non intrusif en une macro · Trampolines courts 4/5 octets · Zéro dépendance</h3>

<p align="center">
  <a href="https://github.com/ez8-co/emock/blob/master/LICENSE"><img src="https://img.shields.io/badge/license-Apache%202.0-brightgreen.svg?style=flat" alt="license" /></a>
  <a href="https://github.com/ez8-co/emock/actions/workflows/ci.yml"><img src="https://img.shields.io/badge/CI-8%2F8%20Archs%20Passing-2ea44f?style=flat" alt="CI" /></a>
  <a href="https://emock-docs.vercel.app"><img src="https://img.shields.io/badge/docs-emock--docs.vercel.app-2563eb.svg?style=flat" alt="Docs" /></a>
  <a href="https://doi.org/10.5281/zenodo.25835169"><img src="https://img.shields.io/badge/DOI-10.5281%2Fzenodo.25835169-059669.svg?style=flat" alt="Zenodo DOI" /></a>
</p>

---

**EMOCK** est une bibliothèque de mocking C/C++ moderne, sans dépendance externe et non intrusive (issue de `mockcpp`). Avec une seule macro `EMOCK(...)`, mockez des fonctions globales C, variadiques, templates, méthodes statiques, ordinaires, virtuelles, surchargées et même privées — **sans modifier le code de production ni ajouter d'interfaces IoC**.

## Points forts

- **Support multi-architectures** : Patch natif et pages trampoline W^X pour **x86 / x86_64**, **ARM64 (Apple Silicon & Linux)**, **ARM32 (ARM & Thumb-2)**, **RISC-V (RV64 & RV32)**, **LoongArch (LA64 & LA32)** et **MIPS (MIPS64 & MIPS32)**.
- **Trampolines à saut court 4/5 octets** : N'écrase que 5 octets sur x86_64 (contre 14 octets classiquement) et 4 octets sur ARM64/RISC-V/LoongArch, protégeant les fonctions courtes adjacentes.
- **Compatible MSVC Incremental Linking (ILT)** : Suit automatiquement les chaînes de sauts `E9`/`EB` sur x86/x64 afin de ne jamais corrompre la table ILT.
- **Support C++17+ `noexcept`** : Prise en charge complète des fonctions libres, variadiques, membres et `const` marquées `noexcept`.
- **Mocking par réflexion de symbole** : Mockez des fonctions `extern "C"` ou privées par signature (`EMOCK("{int}c_func")`) via ELF (`SHT_SYMTAB`/`SHT_DYNSYM`), Mach-O et PDB Windows.
- **Filtrage paresseux `.caller(...)`** : Coût nul lorsqu'inutilisé, mise en cache des adresses de retour, jokers (`"Class::*"`) et repli `_Unwind_Backtrace` pour Android/musl.
- **Diagnostic automatique `[Auto-Fix]`** : Détecte l'oubli du pointeur `this` implicite, les comparaisons de pointeurs `eq(const char*)` et les écarts `.caller()`.

## Plateformes et architectures prises en charge

| Architecture | Saut court | Saut long / Trampoline | Systèmes d'exploitation | Vérifié en CI |
| :--- | :---: | :---: | :--- | :---: |
| **x86_64** | 5 o (`E9 rel32`, ±2 Gio) | 14 o (`FF 25 [rip+0]`) | Linux, macOS, Windows | ✅ Natif |
| **x86 (i386)** | 5 o (`E9 rel32`) | 5 o + trampoline `__thiscall` | Linux, Windows | ✅ Supporté |
| **ARM64 (AArch64)** | 4 o (`B imm26`, ±128 Mio) | 16 o (`LDR x16, #8; BR x16`) | macOS (Apple Silicon), Linux, Android, Windows | ✅ Natif (macOS & Linux) |
| **ARM32 (ARM / Thumb-2)** | — | 8 o ARM / 8–10 o Thumb-2 | Linux, Android | ✅ QEMU (`qemu-arm`) |
| **RISC-V (RV64 / RV32)** | 4 o (`JAL x0`, ±1 Mio) | 20 o RV64 / 16 o RV32 | Linux | ✅ QEMU (`qemu-riscv64`) |
| **LoongArch (LA64 / LA32)** | 4 o (`B offs26`, ±128 Mio) | 20 o LA64 / 12 o LA32 | Linux | ✅ Supporté |
| **MIPS (MIPS64 / MIPS32)** | — | 32 o MIPS64 / 16 o MIPS32 (`$t9` PIC) | Linux | ✅ QEMU (`qemu-mips64el`) |

## Démarrage rapide

```bash
git clone https://github.com/ez8-co/emock.git
cmake -S emock -B emock/build -DCMAKE_BUILD_TYPE=Release -DEMOCK_BUILD_TESTS=ON
cmake --build emock/build --config Release --parallel
ctest --test-dir emock/build -C Release --output-on-failure
```

### Exemple

```cpp
#include <emock/emock.hpp>

int foobar(int x) { return x; }

EMOCK(foobar).expects(once()).with(any()).will(returnValue(1));
ASSERT_EQ(foobar(0), 1);

// Méthode non statique (le 1er paramètre est le pointeur `this`)
void EMOCK_API mock_bar(Foo* self, int x) { /* ... */ }
EMOCK(&Foo::bar).stubs().will(invoke(mock_bar));

EMOCK(low_level_io).expects(once()).caller("DemoService::*").will(returnValue(222));

emock::verify();
emock::reset();
```

## Documentation et liens

- **Documentation en ligne : [https://emock-docs.vercel.app](https://emock-docs.vercel.app)**
- **README complet en anglais : [../README.md](../README.md)**
- **Licence** : Apache-2.0
