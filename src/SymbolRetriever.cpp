/***
   emock is a cross-platform easy-to-use C++ Mock Framework based on mockcpp.
   Copyright [2017] [ez8.co] [orca <orca.zhang@yahoo.com>]

   This library is released under the Apache License, Version 2.0.
   Please see LICENSE file or visit https://github.com/ez8-co/emock for details.
***/

#include <typeinfo>
#include <set>
#include <map>
#include <stack>

#include <emock/SymbolRetriever.h>
#include <emock/TypeString.h>
#include <emock/ReportFailure.h>

#if (_MSC_VER) ||  (__MINGW32__)

	#include <Windows.h>
	#include <DbgHelp.h>
    #include <vector>


    #ifdef _MSC_VER
	    #pragma comment(lib, "Dbghelp.lib")
    #endif

    #ifdef _WIN64 // [
        typedef unsigned __int64  uintptr_t;
    #else // _WIN64 ][
        typedef _W64 unsigned int uintptr_t;
    #endif // _WIN64 ]

#else

	#include <sys/mman.h>
	#include <sys/stat.h>
	#include <fcntl.h>
	#include <string.h>
	#include <unistd.h>
	#include <cassert>
	#include <stdio.h>
    #if defined(__APPLE__) || defined(__GLIBC__)
	    #include <execinfo.h>
    #else
	    #include <unwind.h>
    #endif
	#include <dlfcn.h>
    #if __APPLE__
        #include <mach-o/dyld.h>
        #include <mach-o/fat.h>
        #include <mach-o/nlist.h>
        #include <dlfcn.h>
        #include <ar.h>
        #include <limits.h>
    #else
	    #include <link.h>
        #include <linux/limits.h>
    #endif

#endif

EMOCK_NS_START

    namespace {
        // MIT License
        // Copyright (c) 2010-2017 <http://ez8.co> <orca.zhang@yahoo.com>
        // https://gist.github.com/orca-zhang/fe6610c3d47299439a0fa118c925e29c
        bool MatchString(const char* src, const char* matcher)
        {
            std::stack<std::pair<const char*, const char*> > s;
            // scan from start
            while(*src) {
                // match asterisk
                if(*matcher == '*') {
                    // skip continuous asterisks
                    while(*matcher == '*' && ++matcher);
                    // forward to first match char of src
                    while(*src && *src != *matcher && ++src);
                    // record current position for back-track
                    s.push(std::make_pair(src + 1, matcher - 1));
                }
                // eat one character
                else if(*matcher == '?' || *src == *matcher) {
                    ++src, ++matcher;
                }
                // hit mismatch, then back-track
                else {
                    if(s.empty())
                        return false;
                    src = s.top().first, matcher = s.top().second;
                    s.pop();
                }
            }
            // ignore ending asterisks
            while(*matcher == '*' && ++matcher);
            return (!*src && !*matcher);
        }

        static std::string extractMethodName(const std::string& stringify) {
            size_t start = stringify.find_last_of(':') + 1;
            return stringify.substr(start, stringify.find_last_not_of(')') - start + 1);
        }

#if (_MSC_VER) ||  (__MINGW32__)
        static std::string extractMethodSignatureName(const char* pmf_info, std::string& symbolName, const std::string& stringify) {
#else
        static std::string extractMethodSignatureName(const char* pmf_info, const std::string& stringify) {
#endif
            const char* from = NULL;
            while(*pmf_info) {
                if(*pmf_info == '(')
                    from = pmf_info + 1;
                else if(*pmf_info == ')') {
                    std::string ret(from, pmf_info - from - 1);
                    ret += extractMethodName(stringify);
                    // extract symbol name
#if (_MSC_VER) ||  (__MINGW32__)
                    symbolName = strchr(ret.c_str(), ' ') + 1;
#endif
                    // extract arg list
                    int depth = 0;
                    from = (pmf_info = strchr(pmf_info + 1, '('));
                    while(*pmf_info) {
                        if(*pmf_info == '(')
                            ++depth;
                        else if(*pmf_info == ')')
                            if(!--depth) {
                                ret.append(from, pmf_info - from + 1);
                                const char* tail = pmf_info + 1;
                                if(strncmp(tail, " const", 6) == 0 && (tail[6] == '\0' || tail[6] == ' ')) {
                                    ret += " const";
                                }
                                break;
                            }
                        ++pmf_info;
                    }
                    return ret;
                }
                ++pmf_info;
            }
            return ""; // impossible return
        }

        static bool isInternalEmockFrame(const std::string& name) {
            if (name.empty()) {
                return true;
            }
            if (name.compare(0, 7, "emock::") == 0) {
                return true;
            }
            if (name.find("emock::") != std::string::npos) {
                return true;
            }
            return false;
        }

        static std::string stripFunctionParams(const std::string& sym) {
            size_t lp = sym.find('(');
            if (lp != std::string::npos) {
                return sym.substr(0, lp);
            }
            return sym;
        }
    }

    bool SymbolRetriever::matchName(const std::string& src, const std::string& pattern) {
        return MatchString(src.c_str(), pattern.c_str());
    }

    std::map<void*, std::string> g_callerAddrCache;

#if (_MSC_VER) ||  (__MINGW32__)

    std::map<std::pair<ULONG64, std::string>, std::map<int, std::string> > g_symbolCache;
    void SymbolRetriever::reset() {
        g_symbolCache.clear();
        g_callerAddrCache.clear();
    }

    namespace {
        class DbgHelper
        {
        public:
            DbgHelper() : m_initialized(false) {
                SymSetOptions(SYMOPT_UNDNAME | SYMOPT_LOAD_LINES);
                char exePath[MAX_PATH] = {0};
                const char* searchPath = NULL;
                if (GetModuleFileNameA(NULL, exePath, MAX_PATH) > 0) {
                    char* slash = strrchr(exePath, '\\');
                    if (slash) {
                        *slash = '\0';
                        searchPath = exePath;
                    }
                }
                m_initialized = (SymInitialize(GetCurrentProcess(), searchPath, TRUE) != FALSE);
            }
            ~DbgHelper() {
                if (m_initialized) {
                    SymCleanup(GetCurrentProcess());
                }
            }
        private:
            bool m_initialized;
        };

        static std::string toMangledPrefix(const char* symbolName) {
            std::string ret("?");
            std::vector<std::string> ns;
            const char* to = NULL;
            while((to = strstr(symbolName, "::"))) {
                ns.push_back(std::string(symbolName, to - symbolName));
                symbolName = to + 2;
            }
            ns.push_back(symbolName);
            for(size_t i = ns.size(); i > 0; --i) {
                ret += ns[i - 1];
                ret += '@';
            }
            ret += "@*";
            return ret;
        }

		DWORD64 getModBase(DWORD64 dwAddress) {
			IMAGEHLP_MODULE64 moduleInfo = { sizeof(IMAGEHLP_MODULE64) };
			if (SymGetModuleInfo64(GetCurrentProcess(), dwAddress, &moduleInfo)) {
				return moduleInfo.BaseOfImage;
			}
			return 0;
		}

        std::string getPdbPath(DWORD64 dwAddress) {
            IMAGEHLP_MODULE64 moduleInfo = { sizeof(IMAGEHLP_MODULE64) };
            if(SymGetModuleInfo64(GetCurrentProcess(), dwAddress, &moduleInfo)) {
				const char* p = (char*)&moduleInfo + offsetof(IMAGEHLP_MODULE64, LoadedImageName) + sizeof(moduleInfo.LoadedImageName);
                if(sizeof(IMAGEHLP_MODULE64) > offsetof(IMAGEHLP_MODULE64, LoadedImageName) + sizeof(moduleInfo.LoadedImageName) && *p) {
                    return p;
                }
                else {
                    char filePath[MAX_PATH] = {0};
                    /*
                    typedef enum {
                        sfImage = 0,
                        sfDbg,
                        sfPdb,
                        sfMpd,
                        sfMax
                    } IMAGEHLP_SF_TYPE;
                    */
                    if(SymGetSymbolFile(GetCurrentProcess(), NULL, moduleInfo.ImageName, 2/*sfDbg*/, filePath, MAX_PATH, filePath, MAX_PATH))
                        return filePath;
                }
            }
            return "";
        }

        static BOOL CALLBACK symbolsCallback(PSYMBOL_INFO pSymInfo, ULONG, PVOID UserContext) {
            ((std::set<ULONG64>*)UserContext)->insert(pSymInfo->Address);
            return TRUE;
        }

        static BOOL CALLBACK symbolsCallbackEx(PSYMBOL_INFO pSymInfo, ULONG, PVOID UserContext) {
            ((std::map<ULONG64, std::string>*)UserContext)->insert(std::make_pair(pSymInfo->Address, pSymInfo->Name));
            return TRUE;
        }

        void methodOffset(const std::string& pdbPath, const std::string& mangledPrefix, std::map<std::string, int>& offsets) {
            FILE* fp = fopen(pdbPath.c_str(), "rb");
            if (!fp)
                return;

            const size_t BUFFER_SIZE = 102400;
            char* buffer = new char[BUFFER_SIZE];
            char undecoratedName[MAX_PATH];

            while(!feof(fp)) {
                size_t bufLen = fread(buffer, 1, BUFFER_SIZE, fp);
                char* p = buffer;
                while(p < buffer + bufLen && (p = (char*)memchr(p, mangledPrefix[0], bufLen - (p - buffer)))) {
                    int offset = 0;
                    if(p - buffer > 6) {
                        offset = *(int*)(p - 6);
                    }
                    ++p;
                    size_t remain = bufLen - (p - buffer);
                    if(remain <= MAX_PATH) {
                        memmove(p, buffer, remain);
                        bufLen = fread(buffer + remain, 1, BUFFER_SIZE - remain, fp) + remain;
                        p = buffer;
                    }
                    if(MatchString(p, &mangledPrefix[1])) {
                        if(UnDecorateSymbolName(p - 1, undecoratedName, MAX_PATH,
                                           UNDNAME_NO_MEMBER_TYPE | 
                                           UNDNAME_NO_ACCESS_SPECIFIERS | 
                                           UNDNAME_NO_FUNCTION_RETURNS | 
                                           UNDNAME_NO_THISTYPE)) {
                            offsets[undecoratedName] = offset;
                        }
                        p += strlen(p);
                    }
                    else
                        ++p;
                }
            }

            delete [] buffer;
            fclose(fp);
        }
    }

    void* SymbolRetriever::getMethodAddress(void* p, const std::type_info& info, const std::string& stringify) {
        DbgHelper dbgHelper;
        std::string symbolName;
        std::string signature = extractMethodSignatureName(info.name(), symbolName, stringify);
		std::set<ULONG64> v;
		ULONG64 modBase = getModBase((DWORD64)p);
        SymEnumSymbols(GetCurrentProcess(), modBase, modBase > 0 ? symbolName.c_str() : std::string("*!").append(symbolName).c_str(), symbolsCallback, &v);
        if(v.empty()) {
            EMOCK_REPORT_FAILURE(std::string("Failed to find symbol of [").append(stringify).append("], maybe inlined or not impleted in derived class.").c_str());
            return NULL;
        }
		std::set<ULONG64>::const_iterator itRet = v.begin();
        if(v.size() == 1)
            return (void*)*itRet;
        std::map<int, std::string>& offsets = g_symbolCache[std::make_pair(modBase, symbolName)];
        std::map<int, std::string>::const_iterator it;
        if(offsets.empty()) {
			std::string pdbPath = getPdbPath(*itRet);
            if(pdbPath.empty()) {
                EMOCK_REPORT_FAILURE(std::string("Failed to find pdbfile of [").append(stringify).append("]").c_str());
                return NULL;
            }
            std::map<std::string, int> offsetsAux;
            methodOffset(pdbPath, toMangledPrefix(symbolName.c_str()), offsetsAux);
            for(std::map<std::string, int>::const_iterator i = offsetsAux.begin(); i != offsetsAux.end(); ++i)
                offsets[i->second] = i->first;
        }
        if(offsets.size() != v.size()) {
            EMOCK_REPORT_FAILURE(std::string("Symbol size that from 'pdbfile' and 'SymEnumSymbols' API not equal of [").append(stringify).append("]").c_str());
            return NULL;
        }
        for(it = offsets.begin(); it != offsets.end(); ++it, ++itRet) {
            if(it->second == signature)
                return (void*)*itRet;
        }
        EMOCK_REPORT_FAILURE(std::string("Failed to get address of [").append(stringify).append("]").c_str());
        return NULL;
    }

    void* SymbolRetriever::getAddress(std::string& name, const std::string& matcher) {
        DbgHelper dbgHelper;
        size_t pos = matcher.find('@');
        std::string libMatcher((pos == std::string::npos) ? "*" : matcher.substr(pos + 1));
        std::string symMatcherWithoutLib((pos == std::string::npos) ? matcher : matcher.substr(0, pos));
        size_t argPos = symMatcherWithoutLib.find('(');
        std::string symMatcher(argPos == std::string::npos ? symMatcherWithoutLib : symMatcherWithoutLib.substr(0, argPos));
        std::string enumMask(std::string(libMatcher).append("!").append(symMatcher));
        std::map<ULONG64, std::string> m;
        SymEnumSymbols(GetCurrentProcess(), 0, enumMask.c_str(), symbolsCallbackEx, &m);
        if(!m.empty()) {
            // Fast path: unique symbol match (handles extern "C", static, and non-overloaded C++ functions directly!)
            if (m.size() == 1 && argPos == std::string::npos) {
                std::map<ULONG64, std::string>::iterator only = m.begin();
                name = only->second;
                return (void*)only->first;
            }
            std::map<ULONG64, std::string>::iterator itRet = m.begin();
            std::map<int, std::string>& offsets = g_symbolCache[std::make_pair(0, enumMask)];
            std::map<int, std::string>::const_iterator it;
            if(offsets.empty()) {
                std::string pdbPath = getPdbPath((DWORD64)itRet->first);
                if(pdbPath.empty()) {
                    EMOCK_REPORT_FAILURE(std::string("Failed to find pdbfile of [").append(enumMask).append("]").c_str());
                    return NULL;
                }
                std::map<std::string, int> offsetsAux;
                methodOffset(pdbPath, toMangledPrefix(symMatcher.c_str()), offsetsAux);
                for(std::map<std::string, int>::const_iterator i = offsetsAux.begin(); i != offsetsAux.end(); ++i)
                    offsets[i->second] = i->first;
            }
			if (offsets.size() != m.size()) {
				EMOCK_REPORT_FAILURE(std::string("Symbol size that from 'pdbfile' and 'SymEnumSymbols' API not equal of [").append(enumMask).append("]").c_str());
				return NULL;
			}
            // arglist: () -> (void)
            if(argPos != std::string::npos && argPos + 1 < symMatcherWithoutLib.size() && symMatcherWithoutLib[argPos + 1] == ')') {
                symMatcherWithoutLib.insert(argPos + 1, "void");
            }
            for(it = offsets.begin(); it != offsets.end(); ++it) {
                const std::string patThiscall = std::string("__thiscall ")
                                                    .append(symMatcherWithoutLib)
                                                    .append(argPos == std::string::npos ? "(*)" : "");
                const std::string patFree = std::string(symMatcherWithoutLib)
                                                    .append(argPos == std::string::npos ? "(*)" : "");
                // remove mismatch ones (accept either __thiscall member or free/C++ function)
                if(!MatchString(it->second.c_str(), patThiscall.c_str()) &&
                   !MatchString(it->second.c_str(), patFree.c_str()) &&
                   !MatchString(it->second.c_str(), symMatcherWithoutLib.c_str())) {
                    m.erase(itRet++);
                }
                else {
                    itRet->second = it->second;
                    ++itRet;
                }
            }
            if(m.size() == 1) {
				itRet = m.begin();
                name = itRet->second;
                return (void*)itRet->first;
            }
            std::string info("Failed to get address of [");
            info.append(matcher).append("]. candidates:\n");
            for(itRet = m.begin(); itRet != m.end(); ++itRet) {
                info.append("\t").append(itRet->second).append("\n");
            }
            EMOCK_REPORT_FAILURE(info.c_str());
        }
        else {
            EMOCK_REPORT_FAILURE(std::string("Failed to get address of [").append(matcher).append("], maybe inlined or haven't been overridden in derived class.").c_str());
        }
        return NULL;
    }

    std::string SymbolRetriever::getCallerName() {
        void* frames[32] = {0};
        USHORT captured = CaptureStackBackTrace(0, 32, frames, NULL);
        if (captured == 0) {
            return "";
        }

        bool needDbgHelp = false;
        for (USHORT i = 0; i < captured; ++i) {
            if (!frames[i]) continue;
            std::map<void*, std::string>::const_iterator it = g_callerAddrCache.find(frames[i]);
            if (it == g_callerAddrCache.end()) {
                needDbgHelp = true;
                break;
            }
            if (!isInternalEmockFrame(it->second)) {
                return it->second;
            }
        }

        if (needDbgHelp) {
            DbgHelper dbgHelper;
            unsigned char symBuf[sizeof(SYMBOL_INFO) + MAX_SYM_NAME * sizeof(char)];
            PSYMBOL_INFO pSym = reinterpret_cast<PSYMBOL_INFO>(symBuf);
            for (USHORT i = 0; i < captured; ++i) {
                if (!frames[i]) continue;
                std::map<void*, std::string>::const_iterator it = g_callerAddrCache.find(frames[i]);
                std::string symName;
                if (it != g_callerAddrCache.end()) {
                    symName = it->second;
                } else {
                    memset(symBuf, 0, sizeof(symBuf));
                    pSym->SizeOfStruct = sizeof(SYMBOL_INFO);
                    pSym->MaxNameLen = MAX_SYM_NAME;
                    DWORD64 disp = 0;
                    if (SymFromAddr(GetCurrentProcess(), reinterpret_cast<DWORD64>(frames[i]), &disp, pSym)) {
                        symName = pSym->Name;
                    }
                    g_callerAddrCache[frames[i]] = symName;
                }
                if (!isInternalEmockFrame(symName)) {
                    return symName;
                }
            }
        }
        return "";
    }

#else

    void SymbolRetriever::reset() {
        g_callerAddrCache.clear();
    }

    namespace {
        struct ISymbolCheckor
        {
            virtual void setDlBase(unsigned long long dlBase) = 0;
            virtual bool libCheck(const char* name) const = 0;
            virtual bool libContinue() const = 0;
            virtual bool symContinue(const char* name, unsigned long long addr) = 0;
        };

        struct SymbolEqual : public ISymbolCheckor
        {
            SymbolEqual(const std::string& signature)
                : _signature(signature)
                , _addr(0)
                , _dlBase(0) {
            }
            void setDlBase(unsigned long long dlBase) {
                _dlBase = dlBase;
            }
            inline bool libCheck(const char* name) const {
                return true;
            }
            inline bool libContinue() const {
                return !_addr;
            }
            inline bool symContinue(const char* name, unsigned long long addr) {
                if(name == _signature) {
                    _addr = _dlBase + addr;
                    return false;
                }
                return true;
            }
            unsigned long long getAddr() const {
                return _addr;
            }

        private:
            std::string _signature;
            unsigned long long _addr;
            unsigned long long _dlBase;
        };

        struct SymbolMatcher : public ISymbolCheckor
        {
            SymbolMatcher(const std::string& libMatcher,
                          const std::string& symMatcher,
                          std::map<unsigned long long, std::string>& symMap)
                : _libMatcher(libMatcher)
                , _symMatcher(symMatcher)
                , _dlBase(0)
                , _symMap(symMap) {
            }
            void setDlBase(unsigned long long dlBase) {
                _dlBase = dlBase;
            }
            inline bool libCheck(const char* name) const {
                return MatchString(name, _libMatcher.c_str());
            }
            inline bool libContinue() const {
                return true;
            }
            bool symContinue(const char* name, unsigned long long addr) {
                if(MatchString(name, _symMatcher.c_str()) ||
                   (_symMatcherExact.size() && MatchString(name, _symMatcherExact.c_str()))) {
                    _symMap.insert(std::make_pair(_dlBase + addr, name));
                }
                return true;
            }

            void setExactMatcher(const std::string& exact) {
                _symMatcherExact = exact;
            }

        private:
            std::string _libMatcher;
            std::string _symMatcher;
            std::string _symMatcherExact;
            unsigned long long _dlBase;
            std::map<unsigned long long, std::string>& _symMap;
        };

    #if !__APPLE__
        template<typename Elf_Ehdr, typename Elf_Shdr, typename Elf_Sym>
        bool _findAddr(const char* base, ISymbolCheckor* checkor)
        {
            const Elf_Ehdr* elf_header = (const Elf_Ehdr*)base;
            const Elf_Shdr* elf_section = (const Elf_Shdr*)(base + elf_header->e_shoff);
            for(int i = 0; i < elf_header->e_shnum; ++i) {
                // Scan both SHT_SYMTAB (includes static/internal + extern "C" symbols) and SHT_DYNSYM (stripped .so exports)
                if(elf_section[i].sh_type != SHT_SYMTAB && elf_section[i].sh_type != SHT_DYNSYM) {
                    continue;
                }
                const char* strTab = (const char*)(base + elf_section[elf_section[i].sh_link].sh_offset);
                const Elf_Sym* symTable = (const Elf_Sym*)(base + elf_section[i].sh_offset);
                for(unsigned int j = 0; j < elf_section[i].sh_size / elf_section[i].sh_entsize; ++j) {
                    if(ELF32_ST_TYPE(symTable[j].st_info) != STT_FUNC || !symTable[j].st_value || symTable[j].st_shndx == SHN_UNDEF)
                        continue;
                    const char* symClsName = strTab + symTable[j].st_name;
                    const char* outterLib = strchr(symClsName, '@');
                    if(!checkor->symContinue(getDemangledName(outterLib ? std::string(symClsName, outterLib - symClsName).c_str() : symClsName).c_str(),
                                                symTable[j].st_value))
                        return true;
                }
            }
            return false;
        }
    #endif

        bool findAddrInElf(const char* file_name, ISymbolCheckor* checkor) {
            bool ret = false;
            int fd = -1;
            if((fd = open(file_name, O_RDONLY)) > 0) {
                struct stat sb;
                if(!fstat(fd, &sb)) {
                    char* base = (char*)mmap(NULL, sb.st_size, PROT_READ, MAP_PRIVATE, fd, 0);
                    if(base != MAP_FAILED) {
    #if __APPLE__
                        switch (*(uint32_t*)base) {
                        case FAT_MAGIC:
                        case FAT_CIGAM:
                        case FAT_MAGIC_64:
                        case FAT_CIGAM_64:
                            break;

                        case MH_MAGIC:
                        case MH_CIGAM:
                            {
                                mach_header *header = (mach_header *)base;
                                load_command * lc = (load_command *)(base + sizeof(*header));
                                for (int i=0; i<header->ncmds; ++i) {
                                    if (lc->cmd == LC_SYMTAB) {
                                        symtab_command * symc = (struct symtab_command *)lc;
                                        char * strtab = (char *)base + symc->stroff;
                                        struct nlist * symtab = (struct nlist *)((char*)base + symc->symoff);
                                        for (int j=0; j < symc->nsyms; ++j) {
                                            const struct nlist& sym = symtab[j];
                                            if ((sym.n_type & N_STAB) != 0 || (sym.n_type & N_TYPE) != N_SECT || !sym.n_value)
                                                continue;
                                            const char* symClsName = strtab + sym.n_un.n_strx;
                                            if (symClsName[0] == '_') ++symClsName;
                                            const char* outterLib = strchr(symClsName, '@');
                                            if(!checkor->symContinue(getDemangledName(outterLib ? std::string(symClsName, outterLib - symClsName).c_str() : symClsName).c_str(),
                                                                    (uintptr_t)sym.n_value))
                                                return true;
                                        }
                                    }
                                    lc = (struct load_command *)((uint8_t *)lc + lc->cmdsize);
                                }
                            }
                            break;

                        case MH_MAGIC_64:
                        case MH_CIGAM_64:
                            {
                                mach_header_64 *header = (mach_header_64 *)base;
                                load_command * lc = (load_command *)(base + sizeof(*header));
                                for (int i=0; i<header->ncmds; ++i) {
                                    if (lc->cmd == LC_SYMTAB) {
                                        symtab_command * symc = (struct symtab_command *)lc;
                                        char * strtab = (char *)base + symc->stroff;
                                        struct nlist_64 * symtab = (struct nlist_64 *)((char*)base + symc->symoff);
                                        for (int j=0; j < symc->nsyms; ++j) {
                                            const struct nlist_64& sym = symtab[j];
                                            if ((sym.n_type & N_STAB) != 0 || (sym.n_type & N_TYPE) != N_SECT || !sym.n_value)
                                                continue;
                                            const char* symClsName = strtab + sym.n_un.n_strx;
                                            if (symClsName[0] == '_') ++symClsName;
                                            const char* outterLib = strchr(symClsName, '@');
                                            if(!checkor->symContinue(getDemangledName(outterLib ? std::string(symClsName, outterLib - symClsName).c_str() : symClsName).c_str(),
                                                                    (uintptr_t)sym.n_value))
                                                return true;
                                        }
                                    }
                                    lc = (struct load_command *)((uint8_t *)lc + lc->cmdsize);
                                }
                            }
                            break;

                        //case FT_ARMAG:
                        //    break;

                        default:
                            break;
                        }

    #else
                        switch(base[EI_CLASS]) {
                            case 1:
                              ret = _findAddr<Elf32_Ehdr, Elf32_Shdr, Elf32_Sym>(base, checkor);
                              break;
                            case 2:
                              ret = _findAddr<Elf64_Ehdr, Elf64_Shdr, Elf64_Sym>(base, checkor);
                              break;
                        }
    #endif
                        munmap(base, sb.st_size);
                    }
                }
                close(fd);
            }
            return ret;
        }
    }

    #if !__APPLE__
        struct PhdrCtx {
            ISymbolCheckor* checkor;
            const char* exePath;
            bool stopped;
        };

        static int phdrCallback(struct dl_phdr_info* info, size_t, void* data) {
            PhdrCtx* ctx = static_cast<PhdrCtx*>(data);
            if (ctx->stopped) return 1;
            const char* path = (info->dlpi_name && info->dlpi_name[0] != '\0')
                             ? info->dlpi_name
                             : ctx->exePath;
            if (!path || !path[0]) return 0;
            if (!ctx->checkor->libCheck(path)) return 0;
            // dlpi_addr is 0 for non-PIE ET_EXEC and the exact runtime load slide for PIE/DSO (ET_DYN).
            ctx->checkor->setDlBase(static_cast<unsigned long long>(info->dlpi_addr));
            if (findAddrInElf(path, ctx->checkor)) {
                if (ctx->checkor->libContinue() == false) {
                    ctx->stopped = true;
                    return 1;
                }
            }
            return 0;
        }
    #endif

    void symbolRetrieve(ISymbolCheckor* checkor) {
    #if __APPLE__
        const uint32_t imgCount = _dyld_image_count();
        for (uint32_t i = 0; i < imgCount; ++i) {
            const char* imgName = _dyld_get_image_name(i);
            if (!imgName || !checkor->libCheck(imgName))
                continue;
            // Must set ASLR slide BEFORE scanning Mach-O symbol table!
            const intptr_t slide = _dyld_get_image_vmaddr_slide(i);
            checkor->setDlBase(static_cast<unsigned long long>(slide));
            if (findAddrInElf(imgName, checkor)) {
                if (checkor->libContinue() == false)
                    return;
            }
        }
    #else
        char file_name[PATH_MAX] = {0};
        ssize_t n = readlink("/proc/self/exe", file_name, PATH_MAX - 1);
        if (n > 0) file_name[n] = '\0';
        PhdrCtx ctx = { checkor, file_name, false };
        dl_iterate_phdr(phdrCallback, &ctx);
    #endif
    }

    void* SymbolRetriever::getMethodAddress(void*, const std::type_info& info, const std::string& stringify) {
        std::string signature = extractMethodSignatureName(getDemangledName(info.name()).c_str(), stringify);
        SymbolEqual se(signature);
        symbolRetrieve(&se);
        if(se.getAddr()) {
            return (void*)se.getAddr();
        }
        EMOCK_REPORT_FAILURE(std::string("Failed to get address of [").append(stringify).append("], maybe inlined or haven't been overridden in derived class.").c_str());
        return NULL;
    }

    void* SymbolRetriever::getAddress(std::string& name, const std::string& matcher) {
        size_t pos = matcher.find('@');
        std::string libMatcher((pos == std::string::npos) ? "*" : matcher.substr(pos + 1));
        std::string symMatcherWithoutLib((pos == std::string::npos) ? matcher : matcher.substr(0, pos));
        std::string symMatcher(symMatcherWithoutLib.find('(') == std::string::npos ? symMatcherWithoutLib + "(*)" : symMatcherWithoutLib);
        std::map<unsigned long long, std::string> symMap;
        SymbolMatcher sm(libMatcher, symMatcher, symMap);
        if (symMatcherWithoutLib.find('(') == std::string::npos) {
            // Also match extern "C" / unmangled symbols without parameter lists
            sm.setExactMatcher(symMatcherWithoutLib);
        }
        symbolRetrieve(&sm);
        if(!symMap.empty()) {
            if(symMap.size() == 1) {
                name = symMap.begin()->second;
                return (void*)symMap.begin()->first;
            }
            std::string info("Failed to get address of [");
            info.append(matcher).append("]. candidates:\n");
            for(std::map<unsigned long long, std::string>::const_iterator it = symMap.begin();
                it != symMap.end();
                ++it) {
                info.append("\t").append(it->second).append("\n");
            }
            EMOCK_REPORT_FAILURE(info.c_str());
        }
        else {
            EMOCK_REPORT_FAILURE(std::string("Failed to get address of [").append(matcher).append("], maybe inlined or haven't been overridden in derived class.").c_str());
        }
        return NULL;
    }

#if !defined(__APPLE__) && !defined(__GLIBC__)
    namespace {
        struct UnwindBacktraceState {
            void** current;
            void** end;
        };

        _Unwind_Reason_Code emockUnwindCallback(struct _Unwind_Context* context, void* arg) {
            UnwindBacktraceState* state = static_cast<UnwindBacktraceState*>(arg);
            uintptr_t pc = _Unwind_GetIP(context);
            if (pc) {
                if (state->current == state->end) {
                    return _URC_END_OF_STACK;
                }
                *state->current++ = reinterpret_cast<void*>(pc);
            }
            return _URC_NO_REASON;
        }
    }
#endif

    std::string SymbolRetriever::getCallerName() {
        void* frames[32] = {0};
#if defined(__APPLE__) || defined(__GLIBC__)
        int captured = backtrace(frames, 32);
#else
        UnwindBacktraceState state = { frames, frames + 32 };
        _Unwind_Backtrace(emockUnwindCallback, &state);
        int captured = static_cast<int>(state.current - frames);
#endif
        if (captured <= 0) {
            return "";
        }
        for (int i = 0; i < captured; ++i) {
            if (!frames[i]) continue;
            std::map<void*, std::string>::const_iterator it = g_callerAddrCache.find(frames[i]);
            std::string symName;
            if (it != g_callerAddrCache.end()) {
                symName = it->second;
            } else {
                Dl_info info;
                if (dladdr(frames[i], &info) && info.dli_sname) {
                    symName = stripFunctionParams(getDemangledName(info.dli_sname));
                }
                g_callerAddrCache[frames[i]] = symName;
            }
            if (!isInternalEmockFrame(symName)) {
                return symName;
            }
        }
        return "";
    }

#endif

EMOCK_NS_END
