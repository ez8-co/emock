<p align="center">
  <a href="../README.md">English</a> ·
  <a href="../README_zh.md">简体中文</a> ·
  <a href="./README_ja.md">日本語</a> ·
  <a href="./README_ko.md">한국어</a> ·
  <a href="./README_de.md">Deutsch</a> ·
  <a href="./README_fr.md">Français</a> ·
  <b>Español</b>
</p>

<p align="center">
  <img src="./logo.png" alt="EMOCK Logo" width="440" />
</p>

<h3 align="center">Mocking C/C++ no intrusivo con una sola macro · Trampolines cortos de 4/5 bytes · Cero dependencias</h3>

<p align="center">
  <a href="https://github.com/ez8-co/emock/blob/master/LICENSE"><img src="https://img.shields.io/badge/license-Apache%202.0-brightgreen.svg?style=flat" alt="license" /></a>
  <a href="https://github.com/ez8-co/emock/actions/workflows/ci.yml"><img src="https://img.shields.io/badge/CI-8%2F8%20Archs%20Passing-2ea44f?style=flat" alt="CI" /></a>
  <a href="https://emock-docs.vercel.app"><img src="https://img.shields.io/badge/docs-emock--docs.vercel.app-2563eb.svg?style=flat" alt="Docs" /></a>
  <a href="https://doi.org/10.5281/zenodo.25835169"><img src="https://img.shields.io/badge/DOI-10.5281%2Fzenodo.25835169-059669.svg?style=flat" alt="Zenodo DOI" /></a>
</p>

---

**EMOCK** es una biblioteca moderna de mocking para C/C++, sin dependencias externas y no intrusiva (evolucionada a partir de `mockcpp`). Con una sola macro `EMOCK(...)` puedes simular funciones globales C, funciones variádicas, plantillas, métodos estáticos, normales, virtuales, sobrecargados e incluso privados — **sin modificar el código de producción ni introducir interfaces IoC**.

## Características principales

- **Soporte multi-arquitectura**: Parcheo nativo y páginas trampolín seguras W^X para **x86 / x86_64**, **ARM64 (Apple Silicon y Linux)**, **ARM32 (ARM y Thumb-2)**, **RISC-V (RV64 y RV32)**, **LoongArch (LA64 y LA32)** y **MIPS (MIPS64 y MIPS32)**.
- **Trampolines de salto corto de 4/5 bytes**: Sobrescribe solo 5 bytes en x86_64 (frente a 14 bytes tradicionales) y 4 bytes en ARM64/RISC-V/LoongArch, evitando corromper funciones cortas adyacentes.
- **Seguro bajo enlace incremental de MSVC (ILT)**: Rastrea automáticamente cadenas de saltos `E9`/`EB` en x86/x64 para proteger la tabla ILT.
- **Soporte completo de `noexcept` en C++17+**: Funciones libres, variádicas, métodos de instancia y métodos `const noexcept`.
- **Mocking por reflexión de símbolos**: Simula funciones `extern "C"` o privadas mediante firma (`EMOCK("{int}c_func")`) usando ELF (`SHT_SYMTAB`/`SHT_DYNSYM`), Mach-O y PDB en Windows.
- **Coincidencia diferida `.caller(...)`**: Cero sobrecarga cuando no se usa, caché de direcciones de retorno, comodines (`"Class::*"`) y soporte `_Unwind_Backtrace` para Android/musl.
- **Diagnóstico automático `[Auto-Fix]`**: Detecta argumentos `this` omitidos, comparaciones de punteros `eq(const char*)` y desajustes de `.caller()`.

## Plataformas y arquitecturas soportadas

| Arquitectura | Salto corto | Salto largo / Trampolín | Sistemas operativos | Verificado en CI |
| :--- | :---: | :---: | :--- | :---: |
| **x86_64** | 5 B (`E9 rel32`, ±2 GiB) | 14 B (`FF 25 [rip+0]`) | Linux, macOS, Windows | ✅ Nativo |
| **x86 (i386)** | 5 B (`E9 rel32`) | 5 B + trampolín `__thiscall` | Linux, Windows | ✅ Soportado |
| **ARM64 (AArch64)** | 4 B (`B imm26`, ±128 MiB) | 16 B (`LDR x16, #8; BR x16`) | macOS (Apple Silicon), Linux, Android, Windows | ✅ Nativo (macOS y Linux) |
| **ARM32 (ARM / Thumb-2)** | — | 8 B ARM / 8–10 B Thumb-2 | Linux, Android | ✅ QEMU (`qemu-arm`) |
| **RISC-V (RV64 / RV32)** | 4 B (`JAL x0`, ±1 MiB) | 20 B RV64 / 16 B RV32 | Linux | ✅ QEMU (`qemu-riscv64`) |
| **LoongArch (LA64 / LA32)** | 4 B (`B offs26`, ±128 MiB) | 20 B LA64 / 12 B LA32 | Linux | ✅ Soportado |
| **MIPS (MIPS64 / MIPS32)** | — | 32 B MIPS64 / 16 B MIPS32 (`$t9` PIC) | Linux | ✅ QEMU (`qemu-mips64el`) |

## Inicio rápido

```bash
git clone https://github.com/ez8-co/emock.git
cmake -S emock -B emock/build -DCMAKE_BUILD_TYPE=Release -DEMOCK_BUILD_TESTS=ON
cmake --build emock/build --config Release --parallel
ctest --test-dir emock/build -C Release --output-on-failure
```

### Ejemplo

```cpp
#include <emock/emock.hpp>

int foobar(int x) { return x; }

EMOCK(foobar).expects(once()).with(any()).will(returnValue(1));
ASSERT_EQ(foobar(0), 1);

// Método no estático (el primer parámetro es el puntero `this`)
void EMOCK_API mock_bar(Foo* self, int x) { /* ... */ }
EMOCK(&Foo::bar).stubs().will(invoke(mock_bar));

EMOCK(low_level_io).expects(once()).caller("DemoService::*").will(returnValue(222));

emock::verify();
emock::reset();
```

## Documentación y enlaces

- **Documentación en línea: [https://emock-docs.vercel.app](https://emock-docs.vercel.app)**
- **README completo en inglés: [../README.md](../README.md)**
- **Licencia**: Apache-2.0
