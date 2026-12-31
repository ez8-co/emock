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

} // namespace

EMOCK_NS_START

#if BUILD_FOR_X64
   #define JMP_CODE_MAX_SIZE sizeof(jmpCodeTemplateLong)
#elif BUILD_FOR_X86
   #define JMP_CODE_MAX_SIZE sizeof(jmpCodeTemplate)
#endif

struct JmpCodeImpl
{
   JmpCodeImpl(const void* from, const void* trampoline, const void* to)
      : m_codeSize(0)
   {
      ::memset(m_code, 0, sizeof(m_code));
#if BUILD_FOR_X64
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
#elif BUILD_FOR_X86
      const void* target = trampoline ? trampoline : to;
      ::memcpy(m_code, jmpCodeTemplate, sizeof(jmpCodeTemplate));
      set_jmp_code(m_code, from, target);
      m_codeSize = sizeof(jmpCodeTemplate);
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
