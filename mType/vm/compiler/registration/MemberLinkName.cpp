#include "MemberLinkName.hpp"
#include "../../MethodSignature.hpp"
#include "../../../ast/nodes/classes/MethodNode.hpp"
#include "../../../types/TypeConversionUtils.hpp"

namespace vm::compiler::registration
{
    std::string MemberLinkName::method(const ast::nodes::classes::MethodNode& node, const std::string& className)
    {
        std::vector<std::string> types;
        for (const auto& [name, type] : node.getGenericParameters())
        {
            // Nullability is tracked separately; the key carries the bare type.
            types.push_back(::types::TypeConversionUtils::stripNullable(type ? type->toString() : "void"));
        }
        return vm::MethodSignature(node.getName(), types).toMangledName(className, node.getIsStatic());
    }

    std::string MemberLinkName::constructor(const std::vector<std::pair<std::string, value::ParameterType>>& params,
                                            const std::string& className)
    {
        const std::string signature = constructorSignature(params);
        return signature.empty() ? className + "::<init>" : className + "::<init>/" + signature;
    }

    std::string MemberLinkName::constructorSignature(
        const std::vector<std::pair<std::string, value::ParameterType>>& params)
    {
        // MYT-282: the ParameterType overload keeps `int[]` for array parameters.
        std::string signature;
        for (size_t i = 0; i < params.size(); ++i)
        {
            if (i > 0) signature += ",";
            signature += ::types::TypeConversionUtils::getTypeDisplayName(params[i].second);
        }
        return signature;
    }
}
