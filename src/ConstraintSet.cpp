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

#include <emock/ConstraintSet.h>
#include <emock/Constraint.h>
#include <emock/Invocation.h>

#include <vector>

EMOCK_NS_START

struct ConstraintSetImpl
{
    typedef std::vector<Constraint*> Vector;

    Vector constraints;

    ~ConstraintSetImpl();

    bool matches(const Invocation& inv) const;

    unsigned int numberOfValidConstraint(void) const;

    std::string toString() const;
};

////////////////////////////////////////////////////////////
std::string
ConstraintSetImpl::toString() const
{
    oss_t oss;

    unsigned int n = numberOfValidConstraint();
    for (unsigned int i = 0; i < n; i++)
    {
      oss << constraints[i]->toString();
      if (i < n-1) oss << ", ";
	 }

    return oss.str();
}

////////////////////////////////////////////////////////////
unsigned int
ConstraintSetImpl::numberOfValidConstraint() const
{
    for (int i = (int)constraints.size()-1; i >= 0; i--)
    {
      if(!isAnyConstraint(constraints[i]))
        return i + 1;
    }
	
    return 0;
}
////////////////////////////////////////////////////////////
ConstraintSetImpl::~ConstraintSetImpl()
{
    for (int i=0; i<(int)constraints.size(); i++)
    {
      delete constraints[i];
    }

    constraints.clear();

	return;
}

////////////////////////////////////////////////////////////
bool
ConstraintSetImpl::matches(const Invocation& inv) const
{
    for (int i=0; i<(int)constraints.size(); i++)
    {
      if (!constraints[i]->eval(inv.getParameter(i+1)))
      {
        return false;
      }
    }

    return true;
}

////////////////////////////////////////////////////////////
#define INIT_CONSTRAINT(i) This->constraints.push_back(p##i)

ConstraintSet::ConstraintSet(unsigned int which, Constraint* p)
   : This(new ConstraintSetImpl())
{
    if(which >= 12 || p == 0) return;

    for(unsigned int i=0; i<which; i++)
    {
        This->constraints.push_back(any());
    }

    
    This->constraints.push_back(p);
}

ConstraintSet::ConstraintSet(
               Constraint* p1
             , Constraint* p2
             , Constraint* p3
             , Constraint* p4
             , Constraint* p5
             , Constraint* p6
             , Constraint* p7
             , Constraint* p8
             , Constraint* p9
             , Constraint* p10
             , Constraint* p11
             , Constraint* p12
   )
   : This(new ConstraintSetImpl())
{
    INIT_CONSTRAINT(1);
    INIT_CONSTRAINT(2);
    INIT_CONSTRAINT(3);
    INIT_CONSTRAINT(4);
    INIT_CONSTRAINT(5);
    INIT_CONSTRAINT(6);
    INIT_CONSTRAINT(7);
    INIT_CONSTRAINT(8);
    INIT_CONSTRAINT(9);
    INIT_CONSTRAINT(10);
    INIT_CONSTRAINT(11);
    INIT_CONSTRAINT(12);
}

////////////////////////////////////////////////////////////
ConstraintSet::~ConstraintSet()
{
    delete This;
}

////////////////////////////////////////////////////////////
bool ConstraintSet::matches(const Invocation& inv) const
{
    return This->matches(inv);    
}

////////////////////////////////////////////////////////////
std::string ConstraintSet::diagnose(const Invocation& inv) const
{
    oss_t oss;
    for (int i = 0; i < (int)This->constraints.size(); ++i)
    {
        Constraint* c = This->constraints[i];
        RefAny& actual = inv.getParameter(i + 1);
        if (!c->eval(actual))
        {
            oss << "  - Arg #" << (i + 1) << " mismatch: expected " << c->toString()
                << ", got " << (actual.empty() ? std::string("<missing>") : actual.toTypeAndValueString()) << "\n";

            const std::string actualType = actual.empty() ? "" : actual.toTypeString();
            const std::string expectedStr = c->toString();

            // Auto-fix rule 1: missing implicit `this` pointer shift on non-static member function
            if (i == 0 && actualType.find('*') != std::string::npos)
            {
                RefAny& nextArg = inv.getParameter(2);
                if (!nextArg.empty() && c->eval(nextArg))
                {
                    oss << "    [Auto-Fix] Arg #1 is a pointer (likely implicit 'this' on a non-static member function), "
                        << "and Arg #2 matches " << expectedStr << ". Shift right with: .with(any(), " << expectedStr << ", ...)\n";
                }
            }

            // Auto-fix rule 2: C-string pointer equality vs content comparison
            if (expectedStr.compare(0, 3, "eq(") == 0 &&
                actualType.find("char") != std::string::npos &&
                actualType.find('*') != std::string::npos)
            {
                oss << "    [Auto-Fix] eq(const char*) compares pointer addresses, not string content. "
                    << "Replace " << expectedStr << " with smirror(\"...\").\n";
            }

            // Auto-fix rule 3: general suggested patch
            if (!actual.empty())
            {
                oss << "    [Suggested Patch] Update Arg #" << (i + 1)
                    << " constraint (or use .which(" << (i + 1) << ", any()) / eq(" << actual.toString() << ")).\n";
            }
        }
    }
    return oss.str();
}

////////////////////////////////////////////////////////////
std::string ConstraintSet::toString() const
{
    oss_t oss;

    oss << ".with(" << This->toString() << ")";

    return oss.str();
}

////////////////////////////////////////////////////////////
void ConstraintSet::verify(void) 
{
}

////////////////////////////////////////////////////////////

EMOCK_NS_END

