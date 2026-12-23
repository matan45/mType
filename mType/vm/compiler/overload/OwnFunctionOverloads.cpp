#include "OwnFunctionOverloads.hpp"
#include "OverloadResolver.hpp"
#include "../../../environment/registry/TypeCatalog.hpp"
#include <algorithm>
#include <iterator>

namespace vm::compiler::overload
{
    OwnFunctionOverloads::Overloads OwnFunctionOverloads::forCall(
        const Overloads& overloads, const ArgumentTypes& argumentTypes,
        const ast::SourceLocation& location, const environment::registry::TypeCatalog& catalog)
    {
        Overloads own;
        std::copy_if(overloads.begin(), overloads.end(), std::back_inserter(own),
                     [](const auto& overload) { return overload && !overload->isFromLibrary(); });
        if (own.empty() || own.size() == overloads.size())
        {
            return overloads;
        }
        const auto result = OverloadResolver::resolveFunctionOverload(own, argumentTypes(), location, catalog);
        const bool accepted = result.isAmbiguous || result.selectedOverload;
        return accepted ? own : overloads;
    }
}
