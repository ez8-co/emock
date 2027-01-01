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

#include <string.h>
#include <stdint.h>

#include "JmpOnlyApiHook.h"
#include "JmpCode.h"
#include "CodeModifier.h"

EMOCK_NS_START

namespace {

inline const void* resolveHookTarget(const void* api)
{
   if (!api)
   {
      return api;
   }
#if EMOCK_ARCH_X64 || EMOCK_ARCH_X86
   // Follow MSVC Incremental Linking Table (ILT) / relative jump thunks (E9 rel32 / EB rel8)
   // so patching the real function body never overwrites adjacent 5-byte ILT entries.
   const unsigned char* code = static_cast<const unsigned char*>(api);
   const unsigned int kMaxJmpChainDepth = 16;
   for (unsigned int depth = 0; depth < kMaxJmpChainDepth; ++depth)
   {
      if (code[0] == 0xE9)
      {
         int32_t offset = 0;
         ::memcpy(&offset, code + 1, sizeof(offset));
         const unsigned char* next = code + 5 + offset;
         if (next == code)
         {
            break;
         }
         code = next;
      }
      else if (code[0] == 0xEB)
      {
         int8_t offset = 0;
         ::memcpy(&offset, code + 1, sizeof(offset));
         const unsigned char* next = code + 2 + offset;
         if (next == code)
         {
            break;
         }
         code = next;
      }
      else
      {
         break;
      }
   }
   return code;
#else
   return api;
#endif
}

inline const void* codeWriteAddress(const void* api)
{
#if EMOCK_ARCH_ARM32
   // Clear Thumb interworking bit 0 when reading/writing instruction bytes.
   return reinterpret_cast<const void*>(reinterpret_cast<uintptr_t>(api) & ~static_cast<uintptr_t>(1u));
#else
   return api;
#endif
}

} // namespace

////////////////////////////////////////////////////////
struct JmpOnlyApiHookImpl
{
   /////////////////////////////////////////////////////
   JmpOnlyApiHookImpl
              ( const void* api
              , const void* trampoline
              , const void* stub)
		: m_resolvedApi(resolveHookTarget(api))
        , m_jmpCode(m_resolvedApi, trampoline, stub)
        , m_originalData(0)
        , m_api(codeWriteAddress(m_resolvedApi))
   {
      startHook();
   }

   /////////////////////////////////////////////////////
   ~JmpOnlyApiHookImpl()
   {
      stopHook();
   }

   /////////////////////////////////////////////////////
   void saveOriginalData()
   {
      m_originalData = new char[m_jmpCode.getCodeSize()];
      ::memcpy(m_originalData, m_api, m_jmpCode.getCodeSize());
   }

   /////////////////////////////////////////////////////
   void startHook()
   {
      saveOriginalData();
      changeCode(m_jmpCode.getCodeData());
   }

   /////////////////////////////////////////////////////
   void stopHook()
   {
      changeCode(m_originalData);
      delete [] m_originalData;
   }

   /////////////////////////////////////////////////////
   void changeCode(const void* data)
   {
      CodeModifier::modify(const_cast<void*>(m_api), data, m_jmpCode.getCodeSize());
   }

   /////////////////////////////////////////////////////
   const void* m_resolvedApi;
   JmpCode m_jmpCode;
   char* m_originalData;
   const void* m_api;
};

/////////////////////////////////////////////////////////////////
JmpOnlyApiHook::JmpOnlyApiHook 
              ( const void* api
              , const void* trampoline
              , const void* stub )
	: This(new JmpOnlyApiHookImpl(api, trampoline, stub))
{
}

/////////////////////////////////////////////////////////////////
JmpOnlyApiHook::~JmpOnlyApiHook()
{
	delete This;
}

/////////////////////////////////////////////////////////////////

EMOCK_NS_END
