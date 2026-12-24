#include "TypeInferenceEngine.hpp"
#include "DeclaredParent.hpp"
#include "NullFactKey.hpp"
#include "NullNarrowingTracker.hpp"
#include "../../../ast/nodes/classes/ClassNode.hpp"
#include "../../../ast/nodes/classes/SuperMemberAccessNode.hpp"
#include "../../../ast/nodes/classes/SuperMethodCallNode.hpp"

// `super.f` is typed as `this.f` is, but starts at the parent class, whose
// type arguments the `extends` clause gives. It had no type at all:
// `bool b = super.count;` compiled.
namespace vm::compiler::types
{
    value::ValueType TypeInferenceEngine::inferSuperFieldType(const std::string& fieldName) const
    {
        if (!currentClassNode || !environment)
        {
            return value::ValueType::VOID;
        }
        return receiverFieldType(currentClassNode->getParentClassName(), fieldName).value_or(value::ValueType::VOID);
    }

    std::string TypeInferenceEngine::inferSuperFieldClassName(const std::string& fieldName) const
    {
        if (!currentClassNode || !environment)
        {
            return "";
        }
        return receiverFieldClassName(currentClassNode->getParentClassName(), fieldName);
    }

    bool TypeInferenceEngine::inferSuperFieldNullable(ast::SuperMemberAccessNode* access) const
    {
        const auto key = NullFactKey::of(access);
        if (key && nullNarrowingTracker && nullNarrowingTracker->isNarrowedNonNull(*key))
        {
            return false;
        }
        const auto parent = currentClassNode && environment ? declaredParentClass(*environment, *currentClassNode)
                                                            : nullptr;
        return parent && fieldNullable(parent, currentClassNode->getClassName(), access->getMemberName());
    }

    // The field the two spellings reach is the same one unless the class has
    // a field of that name itself.
    std::string TypeInferenceEngine::canonicalSuperKey(const std::string& key) const
    {
        const std::string path = key.substr(key.find('.') + 1);
        const std::string field = path.substr(0, path.find('.'));
        const auto current = currentClassNode && environment ? environment->findClass(currentClassNode->getClassName())
                                                             : nullptr;
        return current && !current->getField(field) ? "this." + path : key;
    }

    bool TypeInferenceEngine::superCallNullable(const ast::nodes::classes::SuperMethodCallNode& call) const
    {
        auto cls = currentClassNode && environment ? declaredParentClass(*environment, *currentClassNode) : nullptr;
        for (; cls; cls = cls->getParentClass())
        {
            // The overload is not resolved here, so all of the arity must agree.
            bool found = false;
            for (const auto& method : cls->getAllInstanceMethodOverloads(call.getMethodName()))
            {
                if (method->getParameters().size() != call.getArgumentCount() + 1)
                {
                    continue;
                }
                if (!methodResultNullable(*method, currentClassNode->getClassName(), cls->getName()))
                {
                    return false;
                }
                found = true;
            }
            if (found)
            {
                return true;
            }
        }
        return false;
    }
}
