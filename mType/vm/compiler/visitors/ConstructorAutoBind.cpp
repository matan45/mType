#include "ConstructorAutoBind.hpp"
#include "../../../ast/nodes/classes/ClassNode.hpp"
#include "../../../ast/nodes/classes/FieldNode.hpp"

namespace vm::compiler::visitors
{
    std::vector<AutoBoundField> ConstructorAutoBind::boundFields(const ast::ClassNode& classNode,
                                                                 const Parameters& parameters)
    {
        std::vector<AutoBoundField> bound;
        for (size_t i = 0; i < parameters.size(); ++i)
        {
            for (const auto& field : classNode.getFields())
            {
                const auto* fieldNode = dynamic_cast<const ast::FieldNode*>(field.get());
                if (fieldNode && !fieldNode->getIsStatic() && !fieldNode->getIsFinal() &&
                    fieldNode->getName() == parameters[i].first)
                {
                    bound.push_back({parameters[i].first, i});
                    break;
                }
            }
        }
        return bound;
    }
}
