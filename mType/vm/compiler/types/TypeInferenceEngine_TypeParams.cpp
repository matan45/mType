#include "TypeInferenceEngine.hpp"
#include <string>
#include "../../../environment/registry/ClassDefinition.hpp"
#include "../../../types/TypeConversionUtils.hpp"

namespace vm::compiler::types
{
    namespace
    {
        // "Item[][]" -> "Item"
        std::string stripArraySuffixes(std::string typeName)
        {
            while (typeName.size() >= 2 && typeName.compare(typeName.size() - 2, 2, "[]") == 0)
            {
                typeName.resize(typeName.size() - 2);
            }
            return typeName;
        }
    }

    bool TypeInferenceEngine::isReceiverTypeParameterName(
        const std::string& typeName,
        const std::string& receiverClassName) const
    {
        if (!environment)
        {
            return false;
        }

        // Resolve bindings first (same order as isUnresolvedGenericReturnTypeName):
        // a parameter already bound to a concrete type (Item -> Apple) is not
        // a parameter name any more.
        std::string name = stripArraySuffixes(
            ::types::TypeConversionUtils::stripNullable(resolveGenericType(typeName)));
        std::string receiver = ::types::TypeConversionUtils::extractBaseTypeName(
            ::types::TypeConversionUtils::stripNullable(receiverClassName));
        if (name.empty() || receiver.empty())
        {
            return false;
        }

        // Walk the receiver and its ancestors: an inherited method's return
        // type is spelled with the declaring ancestor's parameter names.
        for (auto cls = environment->findClass(receiver); cls; cls = cls->getParentClass())
        {
            if (cls->hasGenericParameter(name))
            {
                return true;
            }
        }
        return false;
    }
}
