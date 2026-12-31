/***
   emock is a cross-platform easy-to-use C++ Mock Framework based on mockcpp.
   Copyright [2017] [ez8.co] [orca <orca.zhang@yahoo.com>]

   This library is released under the Apache License, Version 2.0.
   Please see LICENSE file or visit https://github.com/ez8-co/emock for details.
***/

#include <string.h>
#include <inttypes.h>
#include <unistd.h>
#include <sys/mman.h>

#if defined(__APPLE__)
#include <mach/mach.h>
#include <mach/mach_vm.h>
#include <libkern/OSCacheControl.h>
#endif

#include "CodeModifier.h"

EMOCK_NS_START

namespace {
    inline size_t runtimePageSize()
    {
        long ps = ::sysconf(_SC_PAGESIZE);
        return (ps > 0) ? static_cast<size_t>(ps) : 4096u;
    }
}

bool CodeModifier::modify(void *dest, const void *src, size_t size)
{
    const size_t page_size = runtimePageSize();
    const uintptr_t start = reinterpret_cast<uintptr_t>(dest) & ~(static_cast<uintptr_t>(page_size) - 1u);
    const uintptr_t end = (reinterpret_cast<uintptr_t>(dest) + size + page_size - 1u) & ~(static_cast<uintptr_t>(page_size) - 1u);
    const size_t len = static_cast<size_t>(end - start);

#if defined(__APPLE__)
    // macOS __TEXT pages have max_protection = R|X, so plain mprotect(R|W|X) fails with EACCES.
    // Request copy-on-write writable protection via mach_vm_protect, patch, invalidate I-cache, then restore R|X.
    kern_return_t kr = mach_vm_protect(
        mach_task_self(),
        static_cast<mach_vm_address_t>(start),
        static_cast<mach_vm_size_t>(len),
        FALSE,
        VM_PROT_READ | VM_PROT_WRITE | VM_PROT_COPY);
    if (kr != KERN_SUCCESS)
    {
        if (::mprotect(reinterpret_cast<void*>(start), len, PROT_EXEC | PROT_WRITE | PROT_READ) != 0)
        {
            return false;
        }
    }

    ::memcpy(dest, src, size);
    sys_icache_invalidate(dest, size);

    mach_vm_protect(
        mach_task_self(),
        static_cast<mach_vm_address_t>(start),
        static_cast<mach_vm_size_t>(len),
        FALSE,
        VM_PROT_READ | VM_PROT_EXECUTE);
    return true;
#else
    if (::mprotect(reinterpret_cast<void*>(start), len, PROT_EXEC | PROT_WRITE | PROT_READ) != 0)
    {
        return false;
    }

    ::memcpy(dest, src, size);

#if defined(__GNUC__) || defined(__clang__)
    __builtin___clear_cache(static_cast<char*>(dest), static_cast<char*>(dest) + size);
#endif

    // Restore W^X (read + execute only) after patching.
    ::mprotect(reinterpret_cast<void*>(start), len, PROT_READ | PROT_EXEC);
    return true;
#endif
}

EMOCK_NS_END
