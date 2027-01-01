/***
   emock is a cross-platform easy-to-use C++ Mock Framework based on mockcpp.
   Copyright [2017] [ez8.co] [orca <orca.zhang@yahoo.com>]

   This library is released under the Apache License, Version 2.0.
   Please see LICENSE file or visit https://github.com/ez8-co/emock for details.
   
   mockcpp is a C/C++ mock framework.
   Copyright [2008] [Darwin Yuan <darwin.yuan@gmail.com>]

   Licensed under the Apache License, Version 2.0 (the "License");
   you may not use this file except in compliance with the License.
   You may obtain a copy of the License at

      http://www.apache.org/licenses/LICENSE-2.0

   Unless required by applicable law or agreed to in writing, software
   distributed under the License is distributed on an "AS IS" BASIS,
   WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
   See the License for the specific language governing permissions and
   limitations under the License.
***/

#ifndef __EMOCK_H
#define __EMOCK_H


#if !defined(EMOCK_NO_NAMESPACE) || (EMOCK_NO_NAMESPACE == 0)
# define EMOCK_NS emock
# define EMOCK_NS_START namespace EMOCK_NS {
# define EMOCK_NS_END }
# define USING_EMOCK_NS using namespace EMOCK_NS;
#else
# define EMOCK_NS 
# define EMOCK_NS_START 
# define EMOCK_NS_END 
# define USING_EMOCK_NS 
#endif

#ifdef _MSC_VER
# define EMOCK_EXPORT __declspec(dllexport)
# define EMOCK_API __stdcall
#else
# define EMOCK_EXPORT
# define EMOCK_API
#endif


#if defined(__x86_64__) || defined(_M_X64) || defined(_M_AMD64)
# define EMOCK_ARCH_X64 1
#else
# define EMOCK_ARCH_X64 0
#endif

#if defined(__i386__) || defined(_M_IX86)
# define EMOCK_ARCH_X86 1
#else
# define EMOCK_ARCH_X86 0
#endif

#if defined(__aarch64__) || defined(_M_ARM64)
# define EMOCK_ARCH_ARM64 1
#else
# define EMOCK_ARCH_ARM64 0
#endif

#if (defined(__arm__) || defined(_M_ARM)) && !EMOCK_ARCH_ARM64
# define EMOCK_ARCH_ARM32 1
#else
# define EMOCK_ARCH_ARM32 0
#endif

#if defined(__riscv) && defined(__riscv_xlen) && (__riscv_xlen == 64)
# define EMOCK_ARCH_RISCV64 1
#else
# define EMOCK_ARCH_RISCV64 0
#endif

#if defined(__riscv) && defined(__riscv_xlen) && (__riscv_xlen == 32)
# define EMOCK_ARCH_RISCV32 1
#else
# define EMOCK_ARCH_RISCV32 0
#endif

#if defined(__loongarch64) || (defined(__loongarch_grlen) && (__loongarch_grlen == 64))
# define EMOCK_ARCH_LOONGARCH64 1
#else
# define EMOCK_ARCH_LOONGARCH64 0
#endif

#if defined(__loongarch__) && !EMOCK_ARCH_LOONGARCH64
# define EMOCK_ARCH_LOONGARCH32 1
#else
# define EMOCK_ARCH_LOONGARCH32 0
#endif

#if defined(__mips64) || (defined(__mips__) && defined(_MIPS_SZPTR) && (_MIPS_SZPTR == 64))
# define EMOCK_ARCH_MIPS64 1
#else
# define EMOCK_ARCH_MIPS64 0
#endif

#if defined(__mips__) && !EMOCK_ARCH_MIPS64
# define EMOCK_ARCH_MIPS32 1
#else
# define EMOCK_ARCH_MIPS32 0
#endif

// Legacy macros kept for backwards compatibility
#define BUILD_FOR_X64 EMOCK_ARCH_X64
#define BUILD_FOR_X86 EMOCK_ARCH_X86

#endif // __EMOCK_H

