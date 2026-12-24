#include "DeclaredFunctions.hpp"

#include "../../../mType/ast/nodes/functions/FunctionNode.hpp"
#include "../../../mType/ast/nodes/statements/ProgramNode.hpp"
#include "../../../mType/ast/utils/InterfaceShape.hpp"
#include "../../../mType/ast/utils/ReflectionDeclarations.hpp"
#include "../../../mType/environment/registry/SignatureUtils.hpp"

namespace mtype::lsp::analysis
{
    std::vector<DeclaredFunction> declaredFunctions(const ast::nodes::statements::ProgramNode& program)
    {
        std::vector<DeclaredFunction> functions;
        const auto aliases = ast::utils::importedNames(program);
        for (const auto& statement : program.getStatements()) {
            const auto* function = dynamic_cast<const ast::nodes::functions::FunctionNode*>(statement.get());
            if (!function) continue;
            const auto signature =
                runtimeTypes::klass::SignatureUtils::generateTypeSignature(function->getParameterTypes());
            functions.push_back({function->getName(), ast::utils::InterfaceShape::spelled(signature, aliases),
                                 function->getLocation()});
        }
        return functions;
    }
}
