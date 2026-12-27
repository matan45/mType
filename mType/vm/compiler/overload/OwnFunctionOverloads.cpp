#include "OwnFunctionOverloads.hpp"
#include <algorithm>
#include <iterator>

namespace vm::compiler::overload
{
    OwnFunctionOverloads::Overloads OwnFunctionOverloads::forCall(const Overloads& overloads, const Resolve& resolve)
    {
        Overloads own;
        std::copy_if(overloads.begin(), overloads.end(), std::back_inserter(own),
                     [](const auto& overload) { return overload && !overload->isFromLibrary(); });
        if (own.empty() || own.size() == overloads.size())
        {
            return overloads;
        }
        return resolve(own).hasViableCandidates ? own : overloads;
    }
}
