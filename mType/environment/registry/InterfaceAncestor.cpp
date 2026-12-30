#include "InterfaceAncestor.hpp"
#include <cstddef>
#include <unordered_set>
#include <utility>
#include "../Environment.hpp"
#include "../../types/TypeConversionUtils.hpp"
#include "../../types/TypeSubstitutionService.hpp"
#include "../../vm/compiler/types/SupertypeProjector.hpp"

namespace runtimeTypes::klass
{
    std::vector<InterfaceAncestor> InterfaceAncestor::of(const environment::Environment& environment,
                                                         const std::string& interfaceName)
    {
        return ofClause(environment,
                        vm::compiler::types::SupertypeProjector(environment).substitutedSupertypes(interfaceName, {}));
    }

    std::vector<InterfaceAncestor> InterfaceAncestor::ofClause(const environment::Environment& environment,
                                                               std::vector<std::string> pending)
    {
        const vm::compiler::types::SupertypeProjector projector(environment);
        const ::types::TypeSubstitutionService substitution;
        std::vector<InterfaceAncestor> ancestors;
        std::unordered_set<std::string> seen;
        for (size_t i = 0; i < pending.size(); ++i)
        {
            const std::string type = pending[i];
            const std::string baseName = substitution.extractBaseTypeName(type);
            const auto definition = environment.findInterface(baseName);
            if (!definition || !seen.insert(::types::TypeConversionUtils::canonicalTypeName(type)).second)
            {
                continue;
            }
            const Bindings bindings =
                projector.bindParameters(baseName, substitution.extractTypeArguments(type)).value_or(Bindings{});
            ancestors.push_back({type, definition, bindings});
            for (auto& supertype : projector.substitutedSupertypes(baseName, bindings))
            {
                pending.push_back(std::move(supertype));
            }
        }
        return ancestors;
    }
}
