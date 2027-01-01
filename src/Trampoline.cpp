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
        #include <libkern/OSCacheControl.h>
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

#if EMOCK_ARCH_X64
    static const uintptr_t kMaxShortJmpDelta = 0x7FFF0000ULL; // ±2GB rel32
#elif EMOCK_ARCH_ARM64 || EMOCK_ARCH_LOONGARCH64 || EMOCK_ARCH_LOONGARCH32
    static const uintptr_t kMaxShortJmpDelta = 0x07FF0000ULL; // ±128MB B imm26
#elif EMOCK_ARCH_RISCV64 || EMOCK_ARCH_RISCV32
    static const uintptr_t kMaxShortJmpDelta = 0x000FF000ULL; // ±1MB JAL imm20
#else
    static const uintptr_t kMaxShortJmpDelta = 0x7FFF0000ULL;
#endif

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

    inline bool isWithinShortJmp(const void* from, const void* to)
    {
        const int64_t delta = static_cast<int64_t>(reinterpret_cast<uintptr_t>(to))
                            - static_cast<int64_t>(reinterpret_cast<uintptr_t>(from));
#if EMOCK_ARCH_X64
        const int64_t rel = delta - 5;
        return rel >= INT32_MIN && rel <= INT32_MAX;
#elif EMOCK_ARCH_ARM64 || EMOCK_ARCH_LOONGARCH64 || EMOCK_ARCH_LOONGARCH32
        return (delta & 3) == 0 && delta >= -0x08000000LL && delta <= 0x07FFFFFCLL;
#elif EMOCK_ARCH_RISCV64 || EMOCK_ARCH_RISCV32
        return (delta & 1) == 0 && delta >= -0x00100000LL && delta <= 0x000FFFFELL;
#else
        (void)delta;
        return true;
#endif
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

        const uintptr_t lo = (dst_addr > min_addr + kMaxShortJmpDelta) ? (dst_addr - kMaxShortJmpDelta) : min_addr;
        const uintptr_t hi = (max_addr - dst_addr > kMaxShortJmpDelta) ? (dst_addr + kMaxShortJmpDelta) : max_addr;

        // Search above dst first, then below dst
        void* allocated = TrampolineAllocateInRange(dst_addr, hi, alloc_size, gran);
        if (!allocated)
            allocated = TrampolineAllocateInRange(lo, dst_addr, alloc_size, gran);

        if (allocated && !isWithinShortJmp(dst, allocated))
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

    inline void writeTrampolineBytes(unsigned char* page_base, size_t /*page_size*/,
                                     unsigned char* slot, const void* code, size_t len)
    {
        (void)page_base;
        ::memcpy(slot, code, len);
        ::FlushInstructionCache(::GetCurrentProcess(), slot, len);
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
        // Allocate W^X-safe RW first; switch to RX after emitting stub bytes (required on Apple Silicon).
        void* allocated = ::mmap(hint, alloc_size, PROT_READ | PROT_WRITE, flags, -1, 0);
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
                if (c1 + real_size <= begin && isWithinShortJmp(dst, reinterpret_cast<void*>(c1)))
                {
                    if (void* a = TrampolineAllocateImpl(c1, real_size))
                    {
                        if (isWithinShortJmp(dst, a)) return a;
                        ::munmap(a, real_size);
                    }
                }
                uintptr_t c2 = alignDownPtr(begin - real_size, page_size);
                if (c2 >= last_end && isWithinShortJmp(dst, reinterpret_cast<void*>(c2)))
                {
                    if (void* a = TrampolineAllocateImpl(c2, real_size))
                    {
                        if (isWithinShortJmp(dst, a)) return a;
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
                if (c1 + real_size <= begin && isWithinShortJmp(dst, reinterpret_cast<void*>(c1)))
                {
                    if (void* a = TrampolineAllocateImpl(c1, real_size))
                    {
                        if (isWithinShortJmp(dst, a)) { ::fclose(fp); return a; }
                        ::munmap(a, real_size);
                    }
                }
                uintptr_t c2 = alignDownPtr(begin - real_size, page_size);
                if (c2 >= last_end && isWithinShortJmp(dst, reinterpret_cast<void*>(c2)))
                {
                    if (void* a = TrampolineAllocateImpl(c2, real_size))
                    {
                        if (isWithinShortJmp(dst, a)) { ::fclose(fp); return a; }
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

    inline void writeTrampolineBytes(unsigned char* page_base, size_t page_size,
                                     unsigned char* slot, const void* code, size_t len)
    {
        ::mprotect(page_base, page_size, PROT_READ | PROT_WRITE);
        ::memcpy(slot, code, len);
    #if defined(__APPLE__)
        sys_icache_invalidate(slot, len);
    #elif defined(__GNUC__) || defined(__clang__)
        __builtin___clear_cache(reinterpret_cast<char*>(slot),
                                reinterpret_cast<char*>(slot) + len);
    #endif
        ::mprotect(page_base, page_size, PROT_READ | PROT_EXEC);
    }

#endif

    struct AllocatedSlot
    {
        unsigned char* slot;
        unsigned char* page_base;
        size_t page_size;
    };

    AllocatedSlot getTrampoline(const void* src, size_t alloc_size)
    {
        const size_t aligned = alignUp(alloc_size, kAlignmentSize);
        AllocatedSlot res = { NULL, NULL, 0 };
        for (std::list<TrampolineInfo>::iterator it = g_trampolines.begin();
             it != g_trampolines.end();
             ++it)
        {
            if (it->size - it->used >= aligned)
            {
                unsigned char* candidate = it->base + it->used;
                if (isWithinShortJmp(src, candidate))
                {
                    res.slot = candidate;
                    res.page_base = it->base;
                    res.page_size = it->size;
                    it->used += aligned;
                    break;
                }
            }
        }
        if (!res.slot)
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
                info.base = trampoline_base;
                g_trampolines.push_back(info);
                res.slot = trampoline_base;
                res.page_base = trampoline_base;
                res.page_size = page_alloc_size;
            }
        }
        return res;
    }

} // namespace

    void* Trampoline::get(const void* src, void* dst)
    {
#if EMOCK_ARCH_X64
        if (!isWithinShortJmp(src, dst))
        {
            // FF 25 00 00 00 00 <abs64> : x64 indirect absolute jump (14 bytes)
            unsigned char code[14] = { 0xFF, 0x25, 0x00, 0x00, 0x00, 0x00,
                                       0, 0, 0, 0, 0, 0, 0, 0 };
            const uintptr_t target = reinterpret_cast<uintptr_t>(dst);
            ::memcpy(&code[6], &target, sizeof(target));
            AllocatedSlot s = getTrampoline(src, sizeof(code));
            if (!s.slot)
                return NULL;
            writeTrampolineBytes(s.page_base, s.page_size, s.slot, code, sizeof(code));
            return s.slot;
        }
        return dst;
#elif EMOCK_ARCH_ARM64
        if (!isWithinShortJmp(src, dst))
        {
            // LDR x16, #8 ; BR x16 ; .quad <abs64> (16 bytes)
            unsigned char code[16];
            const uint32_t ldr_x16 = 0x58000050u;
            const uint32_t br_x16  = 0xD61F0200u;
            const uint64_t target  = static_cast<uint64_t>(reinterpret_cast<uintptr_t>(dst));
            ::memcpy(code + 0, &ldr_x16, 4);
            ::memcpy(code + 4, &br_x16,  4);
            ::memcpy(code + 8, &target,  8);
            AllocatedSlot s = getTrampoline(src, sizeof(code));
            if (!s.slot)
                return NULL;
            writeTrampolineBytes(s.page_base, s.page_size, s.slot, code, sizeof(code));
            return s.slot;
        }
        return dst;
#elif EMOCK_ARCH_RISCV64
        if (!isWithinShortJmp(src, dst))
        {
            // AUIPC t1, 0 ; LD t1, 12(t1) ; JALR x0, 0(t1) ; .quad <abs64> (20 bytes)
            unsigned char code[20];
            const uint32_t auipc_t1 = 0x00000317u;
            const uint32_t ld_t1    = 0x00C33303u;
            const uint32_t jr_t1    = 0x00030067u;
            const uint64_t target   = static_cast<uint64_t>(reinterpret_cast<uintptr_t>(dst));
            ::memcpy(code + 0,  &auipc_t1, 4);
            ::memcpy(code + 4,  &ld_t1,    4);
            ::memcpy(code + 8,  &jr_t1,    4);
            ::memcpy(code + 12, &target,   8);
            AllocatedSlot s = getTrampoline(src, sizeof(code));
            if (!s.slot)
                return NULL;
            writeTrampolineBytes(s.page_base, s.page_size, s.slot, code, sizeof(code));
            return s.slot;
        }
        return dst;
#elif EMOCK_ARCH_LOONGARCH64
        if (!isWithinShortJmp(src, dst))
        {
            // LU12I.W + ORI + LU32I.D + LU52I.D + JIRL $r0, $r12, 0 (20 bytes)
            unsigned char code[20];
            const uint64_t addr = static_cast<uint64_t>(reinterpret_cast<uintptr_t>(dst));
            const uint32_t rd = 12u;
            const uint32_t lu12i_w = 0x14000000u | (static_cast<uint32_t>((addr >> 12) & 0xFFFFFu) << 5) | rd;
            const uint32_t ori     = 0x03800000u | (static_cast<uint32_t>(addr & 0xFFFu) << 10) | (rd << 5) | rd;
            const uint32_t lu32i_d = 0x16000000u | (static_cast<uint32_t>((addr >> 32) & 0xFFFFFu) << 5) | rd;
            const uint32_t lu52i_d = 0x03000000u | (static_cast<uint32_t>((addr >> 52) & 0xFFFu) << 10) | (rd << 5) | rd;
            const uint32_t jirl    = 0x4C000000u | (rd << 5);
            ::memcpy(code + 0,  &lu12i_w, 4);
            ::memcpy(code + 4,  &ori,     4);
            ::memcpy(code + 8,  &lu32i_d, 4);
            ::memcpy(code + 12, &lu52i_d, 4);
            ::memcpy(code + 16, &jirl,    4);
            AllocatedSlot s = getTrampoline(src, sizeof(code));
            if (!s.slot)
                return NULL;
            writeTrampolineBytes(s.page_base, s.page_size, s.slot, code, sizeof(code));
            return s.slot;
        }
        return dst;
#else
        (void)src;
        return dst;
#endif
    }

    void* Trampoline::get4MemFunc(const void* src, void* dst)
    {
#if ((_MSC_VER) || (__MINGW32__)) && EMOCK_ARCH_X86
        // On Windows x86 (__thiscall), `this` arrives in ECX; push it onto the stack
        // before jumping to a __stdcall/__cdecl mock stub taking (Obj* this, ...).
        static const unsigned char ecxToArgList[] = { 0x58, 0x51, 0x50 };
        unsigned char code[sizeof(ecxToArgList) + 5] = { 0x58, 0x51, 0x50, 0xE9, 0, 0, 0, 0 };
        AllocatedSlot s = getTrampoline(src, sizeof(code));
        if (!s.slot)
        {
            return NULL;
        }
        const int32_t rel = static_cast<int32_t>(
            reinterpret_cast<uintptr_t>(dst)
          - reinterpret_cast<uintptr_t>(s.slot)
          - sizeof(code));
        ::memcpy(&code[sizeof(ecxToArgList) + 1], &rel, sizeof(rel));
        writeTrampolineBytes(s.page_base, s.page_size, s.slot, code, sizeof(code));
        return s.slot;
#else
        // On x64/ARM64/ARM32/RISC-V/LoongArch/MIPS ABIs, `this` is passed in the 1st argument register.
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
