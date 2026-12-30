#include "TypeInferenceEngine.hpp"
#include "DeclaredParent.hpp"
#include "NullFactKey.hpp"
#include "NullNarrowingTracker.hpp"
#include "../../../ast/nodes/classes/ClassNode.hpp"
#include "../../../ast/nodes/classes/SuperMemberAccessNode.hpp"

// `super.f` and `super.m()` are typed as `this.f` and `this.m()` are, but
// start at the parent class, whose type arguments the `extends` clause gives.
// They had no type at all: `bool b = super.count;` compiled.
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
        return current && !current->getField(field) ? fieldNullKey(path) : key;
    }

    // The type of `super` in `super.m()`, as the call is compiled: Object
    // for a class without a parent.
    std::string TypeInferenceEngine::superReceiverType() const
    {
        if (!currentClassNode)
        {
            return "";
        }
        return currentClassNode->hasParentClass() ? currentClassNode->getParentClassName() : "Object";
    }
}
