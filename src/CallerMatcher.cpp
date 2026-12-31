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

#include <emock/OutputStringStream.h>
#include <emock/CallerMatcher.h>
#include <emock/Invocation.h>
#include <emock/SymbolRetriever.h>

EMOCK_NS_START

///////////////////////////////////////////////////////////
CallerMatcher::CallerMatcher(const std::string& name)
    : nameOfCaller(name)
{
}

///////////////////////////////////////////////////////////
bool CallerMatcher::matches(const Invocation& inv) const 
{
    const std::string actual = inv.getNameOfCaller();
    if (actual == nameOfCaller) {
        return true;
    }
    if (nameOfCaller.find('*') != std::string::npos || nameOfCaller.find('?') != std::string::npos) {
        return SymbolRetriever::matchName(actual, nameOfCaller);
    }
    return false;
}

///////////////////////////////////////////////////////////
void CallerMatcher::increaseInvoked(const Invocation& inv)
{
}

///////////////////////////////////////////////////////////
void CallerMatcher::verify()
{
}

///////////////////////////////////////////////////////////
std::string CallerMatcher::toString() const
{
    oss_t oss;

    oss << ".caller(" << nameOfCaller << ")";

    return oss.str();
}

///////////////////////////////////////////////////////////
std::string CallerMatcher::diagnose(const Invocation& inv) const
{
    if (matches(inv)) {
        return "";
    }
    const std::string actual = inv.getNameOfCaller();
    oss_t oss;
    oss << "  - Caller mismatch: expected .caller(\"" << nameOfCaller
        << "\"), actual caller \"" << (actual.empty() ? "<unresolved>" : actual) << "\"\n";
    if (!actual.empty()) {
        oss << "    [Auto-Fix] Change to .caller(\"" << actual
            << "\") or wildcard .caller(\"Class::*\"). "
            << "If actual is an outer caller (e.g. main), disable tail-call/inlining (/Od /Ob0 or -O0 -fno-inline).\n";
    } else {
        oss << "    [Auto-Fix] Ensure debug symbols are enabled (/Zi /DEBUG on MSVC, -g -rdynamic on Linux).\n";
    }
    return oss.str();
}

EMOCK_NS_END

