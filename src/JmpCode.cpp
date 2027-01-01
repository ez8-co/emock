/***
   emock is a cross-platform easy-to-use C++ Mock Framework based on mockcpp.
   Copyright [2017] [ez8.co] [orca <orca.zhang@yahoo.com>]

   This library is released under the Apache License, Version 2.0.
   Please see LICENSE file or visit https://github.com/ez8-co/emock for details.
***/

#include <string.h>
#include <stdint.h>
#include <limits.h>

#include "JmpCode.h"

namespace {

#if EMOCK_ARCH_X64 || EMOCK_ARCH_X86

const unsigned char jmpCodeTemplate[] = { 0xE9, 0x00, 0x00, 0x00, 0x00 };

inline bool isRel32Reachable(const void* from, const void* to)
{
   const int64_t delta = static_cast<int64_t>(reinterpret_cast<uintptr_t>(to))
                       - static_cast<int64_t>(reinterpret_cast<uintptr_t>(from))
                       - static_cast<int64_t>(sizeof(jmpCodeTemplate));
   return delta >= INT32_MIN && delta <= INT32_MAX;
}

inline void set_jmp_code(unsigned char base[], const void* from, const void* to)
{
   const int32_t rel = static_cast<int32_t>(
       static_cast<int64_t>(reinterpret_cast<uintptr_t>(to))
     - static_cast<int64_t>(reinterpret_cast<uintptr_t>(from))
     - static_cast<int64_t>(sizeof(jmpCodeTemplate)));
   ::memcpy(&base[1], &rel, sizeof(rel));
}

// FF 25 00 00 00 00 <abs64> : x64 indirect absolute jump (14 bytes)
const unsigned char jmpCodeTemplateLong[] =
   { 0xFF, 0x25, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 };

inline void set_jmp_code_long(unsigned char base[], const void* to)
{
   const uintptr_t target = reinterpret_cast<uintptr_t>(to);
   ::memcpy(&base[6], &target, sizeof(target));
}

#elif EMOCK_ARCH_ARM64

inline bool isArm64BReachable(const void* from, const void* to)
{
   const int64_t delta = static_cast<int64_t>(reinterpret_cast<uintptr_t>(to))
                       - static_cast<int64_t>(reinterpret_cast<uintptr_t>(from));
   return (delta & 3) == 0 && delta >= -0x08000000LL && delta <= 0x07FFFFFCLL;
}

inline size_t encodeArm64ShortJmp(unsigned char base[], const void* from, const void* to)
{
   const int64_t delta = static_cast<int64_t>(reinterpret_cast<uintptr_t>(to))
                       - static_cast<int64_t>(reinterpret_cast<uintptr_t>(from));
   const uint32_t insn = 0x14000000u | (static_cast<uint32_t>(delta >> 2) & 0x03FFFFFFu);
   ::memcpy(base, &insn, sizeof(insn));
   return 4;
}

inline size_t encodeArm64LongJmp(unsigned char base[], const void* to)
{
   // LDR x16, #8 ; BR x16 ; .quad <abs64>
   const uint32_t ldr_x16 = 0x58000050u;
   const uint32_t br_x16  = 0xD61F0200u;
   const uint64_t target  = static_cast<uint64_t>(reinterpret_cast<uintptr_t>(to));
   ::memcpy(base + 0, &ldr_x16, 4);
   ::memcpy(base + 4, &br_x16, 4);
   ::memcpy(base + 8, &target, 8);
   return 16;
}

#elif EMOCK_ARCH_ARM32

inline size_t encodeArm32LongJmp(unsigned char base[], const void* from, const void* to)
{
   const uintptr_t from_addr = reinterpret_cast<uintptr_t>(from);
   const uint32_t target = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(to));
   if (from_addr & 1u)
   {
      // Thumb-2 mode: align literal pool to 4-byte boundary
      const uintptr_t code_addr = from_addr & ~static_cast<uintptr_t>(1u);
      size_t offset = 0;
      if ((code_addr & 3u) != 0)
      {
         const uint16_t nop16 = 0xBF00u;
         ::memcpy(base + offset, &nop16, 2);
         offset += 2;
      }
      // LDR.W pc, [pc, #0] (0xF8DF 0xF000)
      const uint16_t ldr_hw1 = 0xF8DFu;
      const uint16_t ldr_hw2 = 0xF000u;
      ::memcpy(base + offset + 0, &ldr_hw1, 2);
      ::memcpy(base + offset + 2, &ldr_hw2, 2);
      ::memcpy(base + offset + 4, &target, 4);
      return offset + 8;
   }
   else
   {
      // ARM mode: LDR pc, [pc, #-4] ; .word <abs32>
      const uint32_t ldr_pc = 0xE51FF004u;
      ::memcpy(base + 0, &ldr_pc, 4);
      ::memcpy(base + 4, &target, 4);
      return 8;
   }
}

#elif EMOCK_ARCH_RISCV64 || EMOCK_ARCH_RISCV32

inline bool isRiscvJalReachable(const void* from, const void* to)
{
   const int64_t delta = static_cast<int64_t>(reinterpret_cast<uintptr_t>(to))
                       - static_cast<int64_t>(reinterpret_cast<uintptr_t>(from));
   return (delta & 1) == 0 && delta >= -0x00100000LL && delta <= 0x000FFFFELL;
}

inline size_t encodeRiscvShortJmp(unsigned char base[], const void* from, const void* to)
{
   // JAL x0, imm (J-type)
   const int32_t imm = static_cast<int32_t>(
       static_cast<int64_t>(reinterpret_cast<uintptr_t>(to))
     - static_cast<int64_t>(reinterpret_cast<uintptr_t>(from)));
   const uint32_t u = static_cast<uint32_t>(imm);
   const uint32_t insn = 0x0000006Fu
                       | (((u >> 20) & 0x001u) << 31)
                       | (((u >>  1) & 0x3FFu) << 21)
                       | (((u >> 11) & 0x001u) << 20)
                       | (((u >> 12) & 0x0FFu) << 12);
   ::memcpy(base, &insn, sizeof(insn));
   return 4;
}

inline size_t encodeRiscvLongJmp(unsigned char base[], const void* to)
{
   // AUIPC t1(x6), 0 ; LD/LW t1, 12(t1) ; JALR x0, 0(t1) ; <target>
   const uint32_t auipc_t1 = 0x00000317u;
#if EMOCK_ARCH_RISCV64
   const uint32_t load_t1  = 0x00C33303u; // ld x6, 12(x6)
#else
   const uint32_t load_t1  = 0x00C32303u; // lw x6, 12(x6)
#endif
   const uint32_t jr_t1    = 0x00030067u; // jalr x0, 0(x6)
   const uintptr_t target  = reinterpret_cast<uintptr_t>(to);
   ::memcpy(base + 0,  &auipc_t1, 4);
   ::memcpy(base + 4,  &load_t1,  4);
   ::memcpy(base + 8,  &jr_t1,    4);
   ::memcpy(base + 12, &target,   sizeof(target));
   return 12 + sizeof(target);
}

#elif EMOCK_ARCH_LOONGARCH64 || EMOCK_ARCH_LOONGARCH32

inline bool isLoongArchBReachable(const void* from, const void* to)
{
   const int64_t delta = static_cast<int64_t>(reinterpret_cast<uintptr_t>(to))
                       - static_cast<int64_t>(reinterpret_cast<uintptr_t>(from));
   return (delta & 3) == 0 && delta >= -0x08000000LL && delta <= 0x07FFFFFCLL;
}

inline size_t encodeLoongArchShortJmp(unsigned char base[], const void* from, const void* to)
{
   // B offs26: 010100 | d[15:0] | d[25:16]
   const int64_t delta = static_cast<int64_t>(reinterpret_cast<uintptr_t>(to))
                       - static_cast<int64_t>(reinterpret_cast<uintptr_t>(from));
   const uint32_t offs26 = static_cast<uint32_t>(delta >> 2) & 0x03FFFFFFu;
   const uint32_t insn = 0x50000000u
                       | ((offs26 & 0xFFFFu) << 10)
                       | ((offs26 >> 16) & 0x3FFu);
   ::memcpy(base, &insn, sizeof(insn));
   return 4;
}

inline size_t encodeLoongArchLongJmp(unsigned char base[], const void* to)
{
   // Load full address into $r12 ($t0) using pure instructions, then JIRL $r0, $r12, 0
   const uint64_t addr = static_cast<uint64_t>(reinterpret_cast<uintptr_t>(to));
   const uint32_t rd = 12u; // $t0
   const uint32_t lu12i_w = 0x14000000u | (static_cast<uint32_t>((addr >> 12) & 0xFFFFFu) << 5) | rd;
   const uint32_t ori     = 0x03800000u | (static_cast<uint32_t>(addr & 0xFFFu) << 10) | (rd << 5) | rd;
   const uint32_t jirl    = 0x4C000000u | (rd << 5);
#if EMOCK_ARCH_LOONGARCH64
   const uint32_t lu32i_d = 0x16000000u | (static_cast<uint32_t>((addr >> 32) & 0xFFFFFu) << 5) | rd;
   const uint32_t lu52i_d = 0x03000000u | (static_cast<uint32_t>((addr >> 52) & 0xFFFu) << 10) | (rd << 5) | rd;
   ::memcpy(base + 0,  &lu12i_w, 4);
   ::memcpy(base + 4,  &ori,     4);
   ::memcpy(base + 8,  &lu32i_d, 4);
   ::memcpy(base + 12, &lu52i_d, 4);
   ::memcpy(base + 16, &jirl,    4);
   return 20;
#else
   ::memcpy(base + 0, &lu12i_w, 4);
   ::memcpy(base + 4, &ori,     4);
   ::memcpy(base + 8, &jirl,    4);
   return 12;
#endif
}

#elif EMOCK_ARCH_MIPS64 || EMOCK_ARCH_MIPS32

inline size_t encodeMipsLongJmp(unsigned char base[], const void* to)
{
   // Use $t9 ($25) to satisfy MIPS PIC ABI ($t9 must hold target entry address)
   const uint64_t addr = static_cast<uint64_t>(reinterpret_cast<uintptr_t>(to));
   const uint32_t jr_t9 = 0x03200008u; // jr $t9
   const uint32_t nop   = 0x00000000u; // branch delay slot
#if EMOCK_ARCH_MIPS64
   const uint32_t lui_hi = 0x3C190000u | static_cast<uint32_t>((addr >> 48) & 0xFFFFu);
   const uint32_t ori_47 = 0x37390000u | static_cast<uint32_t>((addr >> 32) & 0xFFFFu);
   const uint32_t dsll16 = 0x0019CC38u; // dsll $t9, $t9, 16
   const uint32_t ori_31 = 0x37390000u | static_cast<uint32_t>((addr >> 16) & 0xFFFFu);
   const uint32_t ori_15 = 0x37390000u | static_cast<uint32_t>(addr & 0xFFFFu);
   ::memcpy(base + 0,  &lui_hi, 4);
   ::memcpy(base + 4,  &ori_47, 4);
   ::memcpy(base + 8,  &dsll16, 4);
   ::memcpy(base + 12, &ori_31, 4);
   ::memcpy(base + 16, &dsll16, 4);
   ::memcpy(base + 20, &ori_15, 4);
   ::memcpy(base + 24, &jr_t9,  4);
   ::memcpy(base + 28, &nop,    4);
   return 32;
#else
   const uint32_t lui_hi = 0x3C190000u | static_cast<uint32_t>((addr >> 16) & 0xFFFFu);
   const uint32_t ori_lo = 0x37390000u | static_cast<uint32_t>(addr & 0xFFFFu);
   ::memcpy(base + 0,  &lui_hi, 4);
   ::memcpy(base + 4,  &ori_lo, 4);
   ::memcpy(base + 8,  &jr_t9,  4);
   ::memcpy(base + 12, &nop,    4);
   return 16;
#endif
}

#else
#error "Unsupported CPU architecture in emock JmpCode.cpp"
#endif

} // namespace

EMOCK_NS_START

#if EMOCK_ARCH_X64
   #define JMP_CODE_MAX_SIZE sizeof(jmpCodeTemplateLong)
#elif EMOCK_ARCH_X86
   #define JMP_CODE_MAX_SIZE sizeof(jmpCodeTemplate)
#elif EMOCK_ARCH_ARM64
   #define JMP_CODE_MAX_SIZE 16
#elif EMOCK_ARCH_ARM32
   #define JMP_CODE_MAX_SIZE 10
#elif EMOCK_ARCH_RISCV64
   #define JMP_CODE_MAX_SIZE 20
#elif EMOCK_ARCH_RISCV32
   #define JMP_CODE_MAX_SIZE 16
#elif EMOCK_ARCH_LOONGARCH64
   #define JMP_CODE_MAX_SIZE 20
#elif EMOCK_ARCH_LOONGARCH32
   #define JMP_CODE_MAX_SIZE 12
#elif EMOCK_ARCH_MIPS64
   #define JMP_CODE_MAX_SIZE 32
#elif EMOCK_ARCH_MIPS32
   #define JMP_CODE_MAX_SIZE 16
#endif

struct JmpCodeImpl
{
   JmpCodeImpl(const void* from, const void* trampoline, const void* to)
      : m_codeSize(0)
   {
      ::memset(m_code, 0, sizeof(m_code));
#if EMOCK_ARCH_X64
      if (trampoline && isRel32Reachable(from, trampoline))
      {
         ::memcpy(m_code, jmpCodeTemplate, sizeof(jmpCodeTemplate));
         set_jmp_code(m_code, from, trampoline);
         m_codeSize = sizeof(jmpCodeTemplate);
      }
      else if (isRel32Reachable(from, to))
      {
         ::memcpy(m_code, jmpCodeTemplate, sizeof(jmpCodeTemplate));
         set_jmp_code(m_code, from, to);
         m_codeSize = sizeof(jmpCodeTemplate);
      }
      else
      {
         ::memcpy(m_code, jmpCodeTemplateLong, sizeof(jmpCodeTemplateLong));
         set_jmp_code_long(m_code, to);
         m_codeSize = sizeof(jmpCodeTemplateLong);
      }
#elif EMOCK_ARCH_X86
      const void* target = trampoline ? trampoline : to;
      ::memcpy(m_code, jmpCodeTemplate, sizeof(jmpCodeTemplate));
      set_jmp_code(m_code, from, target);
      m_codeSize = sizeof(jmpCodeTemplate);
#elif EMOCK_ARCH_ARM64
      if (trampoline && isArm64BReachable(from, trampoline))
      {
         m_codeSize = encodeArm64ShortJmp(m_code, from, trampoline);
      }
      else if (isArm64BReachable(from, to))
      {
         m_codeSize = encodeArm64ShortJmp(m_code, from, to);
      }
      else
      {
         m_codeSize = encodeArm64LongJmp(m_code, to);
      }
#elif EMOCK_ARCH_ARM32
      (void)trampoline;
      m_codeSize = encodeArm32LongJmp(m_code, from, to);
#elif EMOCK_ARCH_RISCV64 || EMOCK_ARCH_RISCV32
      if (trampoline && isRiscvJalReachable(from, trampoline))
      {
         m_codeSize = encodeRiscvShortJmp(m_code, from, trampoline);
      }
      else if (isRiscvJalReachable(from, to))
      {
         m_codeSize = encodeRiscvShortJmp(m_code, from, to);
      }
      else
      {
         m_codeSize = encodeRiscvLongJmp(m_code, to);
      }
#elif EMOCK_ARCH_LOONGARCH64 || EMOCK_ARCH_LOONGARCH32
      if (trampoline && isLoongArchBReachable(from, trampoline))
      {
         m_codeSize = encodeLoongArchShortJmp(m_code, from, trampoline);
      }
      else if (isLoongArchBReachable(from, to))
      {
         m_codeSize = encodeLoongArchShortJmp(m_code, from, to);
      }
      else
      {
         m_codeSize = encodeLoongArchLongJmp(m_code, to);
      }
#elif EMOCK_ARCH_MIPS64 || EMOCK_ARCH_MIPS32
      (void)from;
      (void)trampoline;
      m_codeSize = encodeMipsLongJmp(m_code, to);
#endif
   }

   void* getCodeData() const
   {
      return const_cast<unsigned char*>(m_code);
   }

   size_t getCodeSize() const
   {
      return m_codeSize;
   }

   unsigned char m_code[JMP_CODE_MAX_SIZE];
   size_t m_codeSize;
};

JmpCode::JmpCode(const void* from, const void* trampoline, const void* to)
   : This(new JmpCodeImpl(from, trampoline, to))
{
}

JmpCode::~JmpCode()
{
   delete This;
}

void*
JmpCode::getCodeData() const
{
   return This->getCodeData();
}

size_t
JmpCode::getCodeSize() const
{
   return This->getCodeSize();
}

EMOCK_NS_END
