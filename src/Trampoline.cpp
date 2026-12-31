/***
   emock is a cross-platform easy-to-use C++ Mock Framework based on mockcpp.
   Copyright [2017] [ez8.co] [orca <orca.zhang@yahoo.com>]

   This library is released under the Apache License, Version 2.0.
   Please see LICENSE file or visit https://github.com/ez8-co/emock for details.
***/

#include <list>
#include <stdint.h>
#include <limits.h>
#include <string.h>

#include "Trampoline.h"
#include <emock/ReportFailure.h>
#include <emock/ArgumentsMacroHelpers.h>

#if (_MSC_VER) || (__MINGW32__)
    #include <Windows.h>
    #include <cassert>
#else
    #include <sys/mman.h>
    #include <unistd.h>
    #include <stdio.h>
    #if __APPLE__
        #include <limits.h>
        #include <mach/mach_vm.h>
        #include <mach/mach_init.h>
    #else
        #include <linux/limits.h>
    #endif
#endif

EMOCK_NS_START

namespace {

    struct TrampolineInfo
    {
        unsigned char* base;
        size_t size;
        size_t used;
    };

    static std::list<TrampolineInfo> g_trampolines;

    static const uintptr_t kMaxRel32Delta = 0x7FFF0000ULL; // Safely within signed 32-bit rel32 range
    static const size_t kAllocationSize   = 4096;          // 4KB page
    static const size_t kAlignmentSize    = 64;            // 64B slot alignment

    inline size_t alignUp(size_t value, size_t align)
    {
        return (value + align - 1u) & ~(align - 1u);
    }

    inline uintptr_t alignUpPtr(uintptr_t value, uintptr_t align)
    {
        return (value + align - 1u) & ~(align - 1u);
    }

    inline uintptr_t alignDownPtr(uintptr_t value, uintptr_t align)
    {
        return value & ~(align - 1u);
    }

    inline bool isWithinRel32(const void* from, const void* to)
    {
        const int64_t delta = static_cast<int64_t>(reinterpret_cast<uintptr_t>(to))
                            - static_cast<int64_t>(reinterpret_cast<uintptr_t>(from))
                            - 5;
        return delta >= INT32_MIN && delta <= INT32_MAX;
    }

#if (_MSC_VER) || (__MINGW32__)

    void* TrampolineAllocateInRange(uintptr_t lo, uintptr_t hi, size_t alloc_size, uintptr_t gran)
    {
        MEMORY_BASIC_INFORMATION mbi;
        uintptr_t cur = lo;
        while (cur < hi)
        {
            ::memset(&mbi, 0, sizeof(mbi));
            if (!::VirtualQuery(reinterpret_cast<LPCVOID>(cur), &mbi, sizeof(mbi)))
                break;

            assert(mbi.RegionSize != 0);
            const uintptr_t region_base = reinterpret_cast<uintptr_t>(mbi.BaseAddress);
            const uintptr_t region_end  = region_base + mbi.RegionSize;

            if (mbi.State == MEM_FREE)
            {
                uintptr_t candidate = alignUpPtr(region_base > lo ? region_base : lo, gran);
                if (candidate + alloc_size <= region_end && candidate + alloc_size <= hi)
                {
                    void* allocated = ::VirtualAlloc(
                        reinterpret_cast<LPVOID>(candidate),
                        alloc_size,
                        MEM_RESERVE | MEM_COMMIT,
                        PAGE_EXECUTE_READWRITE);
                    if (allocated)
                        return allocated;
                }
            }

            if (region_end <= cur)
                break;
            cur = region_end;
        }
        return NULL;
    }

    void* TrampolineAllocate(const unsigned char* dst, size_t alloc_size)
    {
        SYSTEM_INFO si;
        ::GetSystemInfo(&si);
        const uintptr_t min_addr = reinterpret_cast<uintptr_t>(si.lpMinimumApplicationAddress);
        const uintptr_t max_addr = reinterpret_cast<uintptr_t>(si.lpMaximumApplicationAddress);
        const uintptr_t gran     = si.dwAllocationGranularity ? static_cast<uintptr_t>(si.dwAllocationGranularity) : 65536ULL;
        const uintptr_t dst_addr = reinterpret_cast<uintptr_t>(dst);

        const uintptr_t lo = (dst_addr > min_addr + kMaxRel32Delta) ? (dst_addr - kMaxRel32Delta) : min_addr;
        const uintptr_t hi = (max_addr - dst_addr > kMaxRel32Delta) ? (dst_addr + kMaxRel32Delta) : max_addr;

        // Search above dst first, then below dst
        void* allocated = TrampolineAllocateInRange(dst_addr, hi, alloc_size, gran);
        if (!allocated)
            allocated = TrampolineAllocateInRange(lo, dst_addr, alloc_size, gran);

        if (allocated && !isWithinRel32(dst, allocated))
        {
            ::VirtualFree(allocated, 0, MEM_RELEASE);
            return NULL;
        }
        return allocated;
    }

    inline void TrampolineFree(unsigned char* allocated, size_t /*alloc_size*/)
    {
        ::VirtualFree(allocated, 0, MEM_RELEASE);
    }

#else

    inline size_t runtimePageSize()
    {
        long ps = ::sysconf(_SC_PAGESIZE);
        return (ps > 0) ? static_cast<size_t>(ps) : kAllocationSize;
    }

    void* TrampolineAllocateImpl(uintptr_t addr, size_t alloc_size)
    {
        const uintptr_t page_size = runtimePageSize();
        void* hint = reinterpret_cast<void*>(alignDownPtr(addr, page_size));
        int flags = MAP_PRIVATE | MAP_ANONYMOUS;
    #ifdef MAP_FIXED_NOREPLACE
        flags |= MAP_FIXED_NOREPLACE;
    #endif
        void* allocated = ::mmap(hint, alloc_size, PROT_READ | PROT_WRITE | PROT_EXEC,
                                 flags, -1, 0);
        if (allocated == MAP_FAILED)
            return NULL;
        return allocated;
    }

    void* TrampolineAllocate(const unsigned char* dst, size_t alloc_size)
    {
        const uintptr_t page_size = runtimePageSize();
        const uintptr_t dst_addr  = reinterpret_cast<uintptr_t>(dst);
        const size_t real_size    = alignUp(alloc_size, page_size);
    #if __APPLE__
        uintptr_t last_end = 0;
        while (true)
        {
            mach_vm_address_t address = last_end;
            mach_vm_size_t size = 0;
            uint32_t depth = 2048;
            vm_region_submap_info_data_64_t info;
            mach_msg_type_number_t count = VM_REGION_SUBMAP_INFO_COUNT_64;
            kern_return_t kr = mach_vm_region_recurse(mach_task_self(), &address, &size,
                                                      &depth, (vm_region_recurse_info_t)&info, &count);
            if (kr != KERN_SUCCESS)
                break;

            uintptr_t begin = static_cast<uintptr_t>(address);
            uintptr_t end   = static_cast<uintptr_t>(address + size);
            if (last_end && begin > last_end && (begin - last_end) >= real_size)
            {
                uintptr_t c1 = alignUpPtr(last_end, page_size);
                if (c1 + real_size <= begin && isWithinRel32(dst, reinterpret_cast<void*>(c1)))
                {
                    if (void* a = TrampolineAllocateImpl(c1, real_size))
                    {
                        if (isWithinRel32(dst, a)) return a;
                        ::munmap(a, real_size);
                    }
                }
                uintptr_t c2 = alignDownPtr(begin - real_size, page_size);
                if (c2 >= last_end && isWithinRel32(dst, reinterpret_cast<void*>(c2)))
                {
                    if (void* a = TrampolineAllocateImpl(c2, real_size))
                    {
                        if (isWithinRel32(dst, a)) return a;
                        ::munmap(a, real_size);
                    }
                }
            }
            last_end = end;
        }
    #else
        FILE* fp = ::fopen("/proc/self/maps", "r");
        if (!fp)
        {
            EMOCK_REPORT_FAILURE("Failed to fetch current proc maps");
            return NULL;
        }

        uintptr_t last_end = 0;
        char buf[PATH_MAX + 128];
        while (::fgets(buf, sizeof(buf), fp) != NULL)
        {
            unsigned long begin_ul = 0, end_ul = 0;
            if (::sscanf(buf, "%lx-%lx", &begin_ul, &end_ul) != 2)
                continue;
            uintptr_t begin = static_cast<uintptr_t>(begin_ul);
            uintptr_t end   = static_cast<uintptr_t>(end_ul);
            if (last_end && begin > last_end && (begin - last_end) >= real_size)
            {
                uintptr_t c1 = alignUpPtr(last_end, page_size);
                if (c1 + real_size <= begin && isWithinRel32(dst, reinterpret_cast<void*>(c1)))
                {
                    if (void* a = TrampolineAllocateImpl(c1, real_size))
                    {
                        if (isWithinRel32(dst, a)) { ::fclose(fp); return a; }
                        ::munmap(a, real_size);
                    }
                }
                uintptr_t c2 = alignDownPtr(begin - real_size, page_size);
                if (c2 >= last_end && isWithinRel32(dst, reinterpret_cast<void*>(c2)))
                {
                    if (void* a = TrampolineAllocateImpl(c2, real_size))
                    {
                        if (isWithinRel32(dst, a)) { ::fclose(fp); return a; }
                        ::munmap(a, real_size);
                    }
                }
            }
            last_end = end;
        }
        ::fclose(fp);
    #endif
        (void)dst_addr;
        return NULL;
    }

    inline void TrampolineFree(unsigned char* allocated, size_t alloc_size)
    {
        ::munmap(allocated, alloc_size);
    }

#endif

    unsigned char* getTrampoline(const void* src, size_t alloc_size)
    {
        const size_t aligned = alignUp(alloc_size, kAlignmentSize);
        unsigned char* trampoline = NULL;
        for (std::list<TrampolineInfo>::iterator it = g_trampolines.begin();
             it != g_trampolines.end();
             ++it)
        {
            if (it->size - it->used >= aligned)
            {
                unsigned char* candidate = it->base + it->used;
                if (isWithinRel32(src, candidate))
                {
                    trampoline = candidate;
                    it->used += aligned;
                    break;
                }
            }
        }
        if (!trampoline)
        {
    #if (_MSC_VER) || (__MINGW32__)
            const size_t page_alloc_size = kAllocationSize;
    #else
            const size_t page_alloc_size = alignUp(kAllocationSize, runtimePageSize());
    #endif
            TrampolineInfo info = { NULL, page_alloc_size, aligned };
            unsigned char* trampoline_base = static_cast<unsigned char*>(
                TrampolineAllocate(static_cast<const unsigned char*>(src), info.size));
            if (trampoline_base)
            {
                trampoline = info.base = trampoline_base;
                g_trampolines.push_back(info);
            }
        }
        return trampoline;
    }

} // namespace

#if BUILD_FOR_X64
    // FF 25 00 00 00 00 <abs64> : x64 indirect absolute jump (14 bytes)
    static const unsigned char longJmpCodeTemplate[] =
       { 0xFF, 0x25, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 };
#endif

    void* Trampoline::get(const void* src, void* dst)
    {
#if BUILD_FOR_X64
        if (!isWithinRel32(src, dst))
        {
            unsigned char* trampoline = getTrampoline(src, sizeof(longJmpCodeTemplate));
            if (!trampoline)
            {
                return NULL;
            }
            ::memcpy(trampoline, longJmpCodeTemplate, sizeof(longJmpCodeTemplate));
            const uintptr_t target = reinterpret_cast<uintptr_t>(dst);
            ::memcpy(&trampoline[6], &target, sizeof(target));
        #if defined(__GNUC__) || defined(__clang__)
            __builtin___clear_cache(reinterpret_cast<char*>(trampoline),
                                    reinterpret_cast<char*>(trampoline) + sizeof(longJmpCodeTemplate));
        #endif
            return trampoline;
        }
        return dst;
#elif BUILD_FOR_X86
        return dst;
#endif
    }

    void* Trampoline::get4MemFunc(const void* src, void* dst)
    {
#if ((_MSC_VER) || (__MINGW32__)) && BUILD_FOR_X86
        // On Windows x86 (__thiscall), `this` arrives in ECX; push it onto the stack
        // before jumping to a __stdcall/__cdecl mock stub taking (Obj* this, ...).
        static const unsigned char ecxToArgList[] = { 0x58, 0x51, 0x50 };
        static const unsigned char x86JmpCodeTemplate[] = { 0xE9, 0x00, 0x00, 0x00, 0x00 };
        unsigned char* trampoline = getTrampoline(src, sizeof(ecxToArgList) + sizeof(x86JmpCodeTemplate));
        if (!trampoline)
        {
            return NULL;
        }
        ::memcpy(trampoline, ecxToArgList, sizeof(ecxToArgList));
        ::memcpy(trampoline + sizeof(ecxToArgList), x86JmpCodeTemplate, sizeof(x86JmpCodeTemplate));
        const int32_t rel = static_cast<int32_t>(
            reinterpret_cast<uintptr_t>(dst)
          - reinterpret_cast<uintptr_t>(trampoline)
          - sizeof(x86JmpCodeTemplate)
          - sizeof(ecxToArgList));
        ::memcpy(&trampoline[sizeof(ecxToArgList) + 1], &rel, sizeof(rel));
        return trampoline;
#else
        // On Windows x64 (Microsoft x64 ABI), RCX is already the 1st argument (`this`),
        // and on System V x64/ARM64 RDI/X0 is already the 1st argument.
        return get(src, dst);
#endif
    }

    void Trampoline::reset()
    {
        for (std::list<TrampolineInfo>::iterator it = g_trampolines.begin();
             it != g_trampolines.end();
             ++it)
        {
            TrampolineFree(it->base, it->size);
        }
        g_trampolines.clear();
    }

EMOCK_NS_END
