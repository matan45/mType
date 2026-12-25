#include "MemberLinkName.hpp"
#include "../../MethodSignature.hpp"
#include "../../../ast/nodes/classes/MethodNode.hpp"
#include "../../../environment/registry/SignatureUtils.hpp"

namespace vm::compiler::registration
{
    using runtimeTypes::klass::SignatureUtils;

    std::string MemberLinkName::method(const ast::nodes::classes::MethodNode& node, const std::string& className)
    {
        std::vector<std::string> types;
        for (const auto& [name, type] : node.getGenericParameters())
        {
            types.push_back(SignatureUtils::signatureType(type ? type->toString() : "void"));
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
        return SignatureUtils::generateTypeSignature(params);
    }
}
