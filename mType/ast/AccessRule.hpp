#pragma once
#include "AccessModifier.hpp"

namespace ast
{
    // Whether a member with `modifier` may be used from the class that declares
    // it (`isSameClass`), from a class that extends that one (`isSubclass`) or,
    // with neither, from anywhere else. One rule for the compiler, the VM and
    // the language server.
    inline bool isAccessAllowed(AccessModifier modifier, bool isSameClass, bool isSubclass)
    {
        switch (modifier)
        {
        case AccessModifier::PUBLIC: return true;
        case AccessModifier::PROTECTED: return isSameClass || isSubclass;
        case AccessModifier::PRIVATE: break;
        }
        return isSameClass;
    }
}
