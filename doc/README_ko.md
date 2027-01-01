<p align="center">
  <a href="../README.md">English</a> ·
  <a href="../README_zh.md">简体中文</a> ·
  <a href="./README_ja.md">日本語</a> ·
  <b>한국어</b> ·
  <a href="./README_de.md">Deutsch</a> ·
  <a href="./README_fr.md">Français</a> ·
  <a href="./README_es.md">Español</a>
</p>

<p align="center">
  <img src="./logo.png" alt="EMOCK Logo" width="440" />
</p>

<h3 align="center">단 한 줄의 매크로로 비침투적 C/C++ 함수 모킹 · 4/5바이트 단거리 트램폴린 · 외부 의존성 제로</h3>

<p align="center">
  <a href="https://github.com/ez8-co/emock/blob/master/LICENSE"><img src="https://img.shields.io/badge/license-Apache%202.0-brightgreen.svg?style=flat" alt="license" /></a>
  <a href="https://github.com/ez8-co/emock/actions/workflows/ci.yml"><img src="https://img.shields.io/badge/CI-8%2F8%20Archs%20Passing-2ea44f?style=flat" alt="CI" /></a>
  <a href="https://emock-docs.vercel.app"><img src="https://img.shields.io/badge/docs-emock--docs.vercel.app-2563eb.svg?style=flat" alt="Docs" /></a>
  <a href="https://doi.org/10.5281/zenodo.25835169"><img src="https://img.shields.io/badge/DOI-10.5281%2Fzenodo.25835169-059669.svg?style=flat" alt="Zenodo DOI" /></a>
</p>

---

**EMOCK**은 `mockcpp`에서 발전한 외부 의존성 없는 비침투적 C/C++ 모킹 라이브러리입니다. 프로덕션 코드를 수정하거나 IoC 인터페이스를 도입할 필요 없이 `EMOCK(...)` 매크로 하나로 전역 C 함수, 가변 인자 함수, 템플릿 함수, 정적/일반/가상 멤버 함수, 오버로드 함수 및 심볼 이름 기반 비공개 함수를 모두 모킹할 수 있습니다.

## 주요 기능

- **다중 CPU 아키텍처 지원**: **x86 / x86_64**, **ARM64 (Apple Silicon & Linux)**, **ARM32 (ARM / Thumb-2)**, **RISC-V (RV64 / RV32)**, **LoongArch (LA64 / LA32)**, **MIPS (MIPS64 / MIPS32)** 네이티브 패치 및 W^X 안전 트램폴린 페이지 지원.
- **4/5바이트 단거리 점프 트램폴린**: x86_64에서 5바이트(기존 14바이트 대비 64% 절감), ARM64/RISC-V/LoongArch에서 4바이트만 덮어써 인접한 짧은 함수 손상을 방지.
- **MSVC 증분 링크(ILT) 안전 추적**: x86/x64의 `E9`/`EB` 점프 썽크 체인을 자동 추적하여 5바이트 ILT 테이블 손상을 방지.
- **C++17+ `noexcept` 완벽 지원**: 자유 함수(가변 인자 포함), 일반 멤버 함수 및 `const` 멤버 함수의 `noexcept` 지원.
- **선언 없는 심볼 리플렉션 모킹**: `EMOCK("{int}c_func")` 형식으로 `extern "C"` 및 내부 함수를 심볼 문자열로 모킹 (ELF `SHT_SYMTAB` + `SHT_DYNSYM`, Mach-O, Windows PDB).
- **지연 스택 백트레이스 `.caller(...)`**: 미사용 시 오버헤드 제로, 반환 주소 캐싱, 와일드카드(`"Class::*"`) 매칭 및 Android/musl용 `_Unwind_Backtrace` 지원.
- **자동 진단 및 `[Auto-Fix]` 힌트**: 멤버 함수의 암시적 `this` 누락, `eq(const char*)` 포인터 비교 오류 등을 자동 진단.

## 지원 플랫폼 및 아키텍처

| 아키텍처 | 단거리 점프 | 장거리 점프 / 트램폴린 | 지원 OS | CI 검증 |
| :--- | :---: | :---: | :--- | :---: |
| **x86_64** | 5 B (`E9 rel32`, ±2 GiB) | 14 B (`FF 25 [rip+0]`) | Linux, macOS, Windows | ✅ 네이티브 |
| **x86 (i386)** | 5 B (`E9 rel32`) | 5 B + `__thiscall` 트램폴린 | Linux, Windows | ✅ 지원 |
| **ARM64 (AArch64)** | 4 B (`B imm26`, ±128 MiB) | 16 B (`LDR x16, #8; BR x16`) | macOS (Apple Silicon), Linux, Android, Windows | ✅ 네이티브 (macOS & Linux) |
| **ARM32 (ARM / Thumb-2)** | — | 8 B ARM / 8–10 B Thumb-2 | Linux, Android | ✅ QEMU (`qemu-arm`) |
| **RISC-V (RV64 / RV32)** | 4 B (`JAL x0`, ±1 MiB) | 20 B RV64 / 16 B RV32 | Linux | ✅ QEMU (`qemu-riscv64`) |
| **LoongArch (LA64 / LA32)** | 4 B (`B offs26`, ±128 MiB) | 20 B LA64 / 12 B LA32 | Linux | ✅ 지원 |
| **MIPS (MIPS64 / MIPS32)** | — | 32 B MIPS64 / 16 B MIPS32 (`$t9` PIC) | Linux | ✅ QEMU (`qemu-mips64el`) |

## 빠른 시작

```bash
git clone https://github.com/ez8-co/emock.git
cmake -S emock -B emock/build -DCMAKE_BUILD_TYPE=Release -DEMOCK_BUILD_TESTS=ON
cmake --build emock/build --config Release --parallel
ctest --test-dir emock/build -C Release --output-on-failure
```

### 사용 예제

```cpp
#include <emock/emock.hpp>

int foobar(int x) { return x; }

// 전역 함수 모킹
EMOCK(foobar).expects(once()).with(any()).will(returnValue(1));
ASSERT_EQ(foobar(0), 1);

// 멤버 / 가상 함수 (첫 번째 인자는 암시적 this 포인터)
void EMOCK_API mock_bar(Foo* self, int x) { /* ... */ }
EMOCK(&Foo::bar).stubs().will(invoke(mock_bar));

// 호출자별 분기 (.caller)
EMOCK(low_level_io).expects(once()).caller("DemoService::*").will(returnValue(222));

emock::verify();
emock::reset();
```

## 문서 및 링크

- **온라인 문서 사이트: [https://emock-docs.vercel.app](https://emock-docs.vercel.app)**
- **전체 영문 README: [../README.md](../README.md)**
- **라이선스**: Apache-2.0
