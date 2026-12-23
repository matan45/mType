#include "UnqualifiedCallTarget.hpp"
#include <memory>
#include "../../../ast/nodes/classes/ClassNode.hpp"
#include "../../../ast/nodes/classes/MethodNode.hpp"
#include "../../../ast/nodes/functions/FunctionCallNode.hpp"
#include "../../../environment/Environment.hpp"
#include "../../../environment/registry/ClassDefinition.hpp"
#include "../../../environment/registry/MethodDefinition.hpp"

namespace vm::compiler::types
{
    namespace
    {
        // The class being compiled declares `name` with this arity and kind
        // (its registry entry is not complete while its bodies compile).
        bool classNodeDeclares(const ast::ClassNode& classNode, const std::string& name,
                               size_t argCount, bool isStatic)
        {
            for (const auto& method : classNode.getMethods())
            {
                const auto* methodNode = dynamic_cast<const ast::MethodNode*>(method.get());
                if (methodNode && methodNode->getName() == name &&
                    methodNode->getParameterCount() == argCount && methodNode->getIsStatic() == isStatic)
                {
                    return true;
                }
            }
            return false;
        }

        // An ancestor declares `name` with this arity: +1 static, -1 instance, 0 neither.
        int ancestorDeclares(const std::shared_ptr<runtimeTypes::klass::ClassDefinition>& ancestor,
                             const std::string& name, size_t argCount)
        {
            for (const auto& overload : ancestor->getAllInstanceMethodOverloads(name))
            {
                if (overload->getUnifiedParameters().size() == argCount)
                {
                    return -1;
                }
            }
            for (const auto& overload : ancestor->getAllStaticMethodOverloads(name))
            {
                if (overload->getUnifiedParameters().size() == argCount)
                {
                    return 1;
                }
            }
            return 0;
        }
    }

    std::optional<std::string> UnqualifiedCallTarget::staticCall(const ast::ClassNode* classNode,
                                                                 bool inInstanceMethod,
                                                                 bool inStaticMethod,
                                                                 const environment::Environment& env,
                                                                 const std::string& name,
                                                                 size_t argCount)
    {
        if (!classNode || !(inInstanceMethod || inStaticMethod) || name.find("::") != std::string::npos)
        {
            return std::nullopt;
        }
        const std::string qualified = classNode->getClassName() + "::" + name;
        if (inInstanceMethod && classNodeDeclares(*classNode, name, argCount, false))
        {
            return std::nullopt;
        }
        if (classNodeDeclares(*classNode, name, argCount, true))
        {
            return qualified;
        }

        const auto classDef = env.findClass(classNode->getClassName());
        for (auto ancestor = classDef ? classDef->getParentClass() : nullptr; ancestor;
             ancestor = ancestor->getParentClass())
        {
            const int kind = ancestorDeclares(ancestor, name, argCount);
            if (kind < 0 && inInstanceMethod)
            {
                return std::nullopt;
            }
            if (kind > 0)
            {
                return qualified;
            }
        }
        return std::nullopt;
    }

    const ast::MethodNode* UnqualifiedCallTarget::instanceMethod(const ast::ClassNode* classNode,
                                                                 bool inInstanceMethod,
                                                                 const std::string& name,
                                                                 size_t argCount)
    {
        if (!classNode || !inInstanceMethod)
        {
            return nullptr;
        }
        for (const auto& method : classNode->getMethods())
        {
            const auto* methodNode = dynamic_cast<const ast::MethodNode*>(method.get());
            if (methodNode && methodNode->getName() == name &&
                methodNode->getParameterCount() == argCount && !methodNode->getIsStatic())
            {
                return methodNode;
            }
        }
        return nullptr;
    }

    std::string UnqualifiedCallTarget::nameOf(const ast::FunctionCallNode& call,
                                              const ast::ClassNode* classNode,
                                              bool inInstanceMethod,
                                              bool inStaticMethod,
                                              const environment::Environment& env)
    {
        const std::string& written = call.getFunctionName();
        const size_t argCount = call.getArgumentCount();
        if (auto qualified = staticCall(classNode, inInstanceMethod, inStaticMethod, env, written, argCount))
        {
            return *qualified;
        }
        return instanceMethod(classNode, inInstanceMethod, written, argCount) ? written : call.getImportedName();
    }
}
