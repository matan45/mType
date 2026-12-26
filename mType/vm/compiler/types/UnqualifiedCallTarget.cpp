#include "UnqualifiedCallTarget.hpp"
#include <algorithm>
#include <memory>
#include "GetClassIntrinsic.hpp"
#include "../../../ast/nodes/classes/ClassNode.hpp"
#include "../../../ast/nodes/classes/MethodCallNode.hpp"
#include "../../../ast/nodes/classes/MethodNode.hpp"
#include "../../../ast/nodes/functions/FunctionCallNode.hpp"
#include "../../../environment/Environment.hpp"
#include "../../../environment/registry/ClassDefinition.hpp"
#include "../../../environment/registry/FunctionRegistry.hpp"
#include "../../../environment/registry/MethodDefinition.hpp"
#include "../../../environment/registry/NativeRegistry.hpp"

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

        // The class being compiled declares a generic instance method `name`
        // with this arity.
        bool declaresGenericMethod(const ast::ClassNode& classNode, const std::string& name, size_t argCount)
        {
            const auto& methods = classNode.getMethods();
            return std::any_of(methods.begin(), methods.end(), [&](const auto& method) {
                const auto* methodNode = dynamic_cast<const ast::MethodNode*>(method.get());
                return methodNode && methodNode->isGeneric() && methodNode->getName() == name &&
                       methodNode->getParameterCount() == argCount && !methodNode->getIsStatic();
            });
        }

        // The declared parameters, without `this`. The built-in Object's methods
        // have no unified parameters; their others include `this`.
        size_t parameterCount(const runtimeTypes::klass::MethodDefinition& method)
        {
            if (!method.getUnifiedParameters().empty())
            {
                return method.getUnifiedParameters().size();
            }
            const auto& parameters = method.getParameters();
            return parameters.size() - (!parameters.empty() && parameters.front().first == "this" ? 1 : 0);
        }

        // An ancestor declares `name` with this arity: +1 static, -1 instance, 0 neither.
        int ancestorDeclares(const std::shared_ptr<runtimeTypes::klass::ClassDefinition>& ancestor,
                             const std::string& name, size_t argCount)
        {
            for (const auto& overload : ancestor->getAllInstanceMethodOverloads(name))
            {
                if (parameterCount(*overload) == argCount)
                {
                    return -1;
                }
            }
            for (const auto& overload : ancestor->getAllStaticMethodOverloads(name))
            {
                if (parameterCount(*overload) == argCount)
                {
                    return 1;
                }
            }
            return 0;
        }

        // The class being compiled has static methods called `name`, and there
        // is no function of that name.
        bool namesOwnStaticOnly(const ast::ClassNode* classNode, const environment::Environment& env,
                                const std::string& name)
        {
            const auto classDef = classNode ? env.findClass(classNode->getClassName()) : nullptr;
            if (!classDef || classDef->getAllStaticMethodOverloads(name).empty())
            {
                return false;
            }
            const auto functions = env.getFunctionRegistry();
            const auto natives = env.getNativeRegistry();
            return (!functions || functions->getAllFunctionOverloads(name).empty()) &&
                   (!natives || !natives->hasNativeFunction(name));
        }

        bool inheritsInstanceMethod(const environment::Environment& env, const std::string& className,
                                    const std::string& name, size_t argCount)
        {
            const auto isInherited = [&](const runtimeTypes::klass::ClassDefinition& ancestor)
            {
                const auto overloads = ancestor.getAllInstanceMethodOverloads(name);
                return std::any_of(overloads.begin(), overloads.end(), [argCount](const auto& overload)
                {
                    return parameterCount(*overload) == argCount &&
                           overload->getAccessModifier() != ast::AccessModifier::PRIVATE;
                });
            };
            const auto classDef = env.findClass(className);
            for (auto ancestor = classDef ? classDef->getParentClass() : nullptr; ancestor;
                 ancestor = ancestor->getParentClass())
            {
                if (isInherited(*ancestor))
                {
                    return true;
                }
            }
            // A value class has no parent, but is an Object as well.
            const auto object = env.findClass("Object");
            return object && isInherited(*object);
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

    ast::MethodCallNode* UnqualifiedCallTarget::callOnThis(const ast::ClassNode* classNode,
                                                           bool inInstanceMethod,
                                                           const environment::Environment& env,
                                                           ast::FunctionCallNode& call)
    {
        const std::string& name = call.getFunctionName();
        const size_t argCount = call.getArgumentCount();
        if (!classNode || !inInstanceMethod || name.find("::") != std::string::npos)
        {
            return nullptr;
        }
        if (instanceMethod(classNode, inInstanceMethod, name, argCount))
        {
            const bool isGeneric = call.hasGenericTypeArguments() || declaresGenericMethod(*classNode, name, argCount);
            return isGeneric ? &call.asCallOnThis() : nullptr;
        }
        if (staticCall(classNode, inInstanceMethod, false, env, name, argCount))
        {
            return nullptr;
        }
        const bool isGetClass = name == GetClassIntrinsic::METHOD && argCount == 0 && !call.hasGenericTypeArguments();
        if (!isGetClass && !inheritsInstanceMethod(env, classNode->getClassName(), name, argCount))
        {
            return nullptr;
        }
        return &call.asCallOnThis();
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
        if (instanceMethod(classNode, inInstanceMethod, written, argCount))
        {
            return written;
        }
        const bool isOwnStatic = call.getImportedName() == written && namesOwnStaticOnly(classNode, env, written);
        return isOwnStatic ? classNode->getClassName() + "::" + written : call.getImportedName();
    }
}
