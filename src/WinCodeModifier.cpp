/***
   emock is a cross-platform easy-to-use C++ Mock Framework based on mockcpp.
   Copyright [2017] [ez8.co] [orca <orca.zhang@yahoo.com>]

   This library is released under the Apache License, Version 2.0.
   Please see LICENSE file or visit https://github.com/ez8-co/emock for details.
***/

#include <Windows.h>

#include "CodeModifier.h"

EMOCK_NS_START

bool CodeModifier::modify(void *dest, const void *src, size_t size)
{
	DWORD  dwOldProtect(0);
	DWORD  dwReadWrite(PAGE_EXECUTE_READWRITE); // modify code segment must use PAGE_EXECUTE_READWRITE.

	BOOL  bRet = ::VirtualProtect(dest, size, dwReadWrite, &dwOldProtect);
	bRet =  bRet &&
		::WriteProcessMemory(::GetCurrentProcess(), dest, src, size, NULL);
	if (bRet)
	{
		::FlushInstructionCache(::GetCurrentProcess(), dest, size);
	}
	DWORD dwDummy(0);
	BOOL bRestore = ::VirtualProtect(dest, size, dwOldProtect, &dwDummy);
	return (bRet == TRUE) && (bRestore == TRUE);
}

EMOCK_NS_END
