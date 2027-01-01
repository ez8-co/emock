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

#include <stdint.h>
#include <string.h>

#include <emock/ApiHookTargetResolver.h>

USING_EMOCK_NS

ApiHookTargetResolver::JmpInstruction ApiHookTargetResolver::analyzeInstruction(const unsigned char* code)
{
#if EMOCK_ARCH_X64 || EMOCK_ARCH_X86
    if (code[0] == 0xE9 || code[0] == 0xEB)
    {
        return JmpRelative;
    }
    if (code[0] == 0xFF && code[1] == 0x25)
    {
        return JmpAbsolute;
    }
#else
    (void)code;
#endif
    return JmpOther;
}

const void* ApiHookTargetResolver::getChainTarget(const void* from, unsigned int max_depth)
{
    if (!from)
    {
        return from;
    }

#if EMOCK_ARCH_X64 || EMOCK_ARCH_X86
    const unsigned char* code = static_cast<const unsigned char*>(from);
    for (unsigned int depth = 0; depth < max_depth; ++depth)
    {
        const unsigned char* next = code;
        switch (analyzeInstruction(code))
        {
        case JmpRelative:
            next = resolveRelativeJump(code);
            break;
        case JmpAbsolute:
            next = resolveAbsoluteJump(code);
            break;
        case JmpOther:
        default:
            return code;
        }
        if (!next || next == code)
        {
            return code;
        }
        code = next;
    }
    return code;
#else
    (void)max_depth;
    return from;
#endif
}

const unsigned char* ApiHookTargetResolver::resolveRelativeJump(const unsigned char* code)
{
#if EMOCK_ARCH_X64 || EMOCK_ARCH_X86
    if (code[0] == 0xE9)
    {
        int32_t offset = 0;
        ::memcpy(&offset, code + 1, sizeof(offset));
        return code + 5 + offset;
    }
    if (code[0] == 0xEB)
    {
        int8_t offset = 0;
        ::memcpy(&offset, code + 1, sizeof(offset));
        return code + 2 + offset;
    }
#endif
    return code;
}

const unsigned char* ApiHookTargetResolver::resolveAbsoluteJump(const unsigned char* code)
{
#if EMOCK_ARCH_X64
    // FF 25 [disp32] on x64 uses RIP-relative signed 32-bit displacement
    int32_t disp = 0;
    ::memcpy(&disp, code + 2, sizeof(disp));
    const uintptr_t rip = reinterpret_cast<uintptr_t>(code) + 6u;
    const uintptr_t slot = static_cast<uintptr_t>(static_cast<intptr_t>(rip) + static_cast<intptr_t>(disp));
    const unsigned char* target = NULL;
    ::memcpy(&target, reinterpret_cast<const void*>(slot), sizeof(target));
    return target;
#elif EMOCK_ARCH_X86
    // FF 25 [addr32] on x86 uses an absolute 32-bit indirect address
    uint32_t addr = 0;
    ::memcpy(&addr, code + 2, sizeof(addr));
    const unsigned char* target = NULL;
    ::memcpy(&target, reinterpret_cast<const void*>(static_cast<uintptr_t>(addr)), sizeof(target));
    return target;
#else
    return code;
#endif
}
