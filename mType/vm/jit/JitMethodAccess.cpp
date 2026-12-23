#include "JitMethodAccess.hpp"
#include "JitCallerClass.hpp"
#include "JitContext.hpp"
#include "../../ast/AccessModifier.hpp"
#include "../../environment/Environment.hpp"
#include "../../environment/registry/ClassDefinition.hpp"
#include "../../environment/registry/ClassRegistry.hpp"
#include "../../environment/registry/MethodDefinition.hpp"
#include "../../environment/registry/SignatureUtils.hpp"
#include "../../errors/AccessViolationException.hpp"

namespace vm::jit
{
    using ast::AccessModifier;

    namespace
    {
        void require(const std::string& methodName, AccessModifier modifier, const std::string& owner,
                     JitContext* ctx, size_t ip)
        {
            const std::string caller = JitCallerClass::of(*ctx);
            if (caller == owner ||
                (modifier == AccessModifier::PROTECTED && JitCallerClass::isSubclassOf(caller, owner, *ctx)))
            {
                return;
            }
            throw errors::AccessViolationException(methodName, "method", modifier, owner,
                                                   caller.empty() ? "global scope" : caller,
                                                   JitCallerClass::locationOf(*ctx, ip));
        }

        // MYT-623: a protected method the calling class declares stays
        // callable there when dispatch reaches a subclass's override.
        bool callerDeclaresOverridden(const std::string& owner, const std::string& callName, size_t argCount,
                                      const JitContext& ctx)
        {
            const std::string caller = JitCallerClass::of(ctx);
            if (caller.empty() || !JitCallerClass::isSubclassOf(owner, caller, ctx))
            {
                return false;
            }
            auto callerClass = ctx.environment->getClassRegistry()->findClass(caller);
            if (!callerClass)
            {
                return false;
            }
            const auto declared = callerClass->findInstanceMethodForCallNameCached(callName, argCount);
            return declared.method && declared.method->getAccessModifier() != AccessModifier::PRIVATE;
        }
    }

    void JitMethodAccess::requireInstance(const runtimeTypes::klass::ClassDefinition& receiverClass,
                                          const std::string& callName, size_t argCount, JitContext* ctx, size_t ip)
    {
        const auto found = receiverClass.findInstanceMethodForCallNameCached(callName, argCount);
        if (!found.method || found.method->getAccessModifier() == AccessModifier::PUBLIC)
        {
            return;
        }
        const AccessModifier modifier = found.method->getAccessModifier();
        if (modifier == AccessModifier::PROTECTED &&
            callerDeclaresOverridden(found.definingClassName, callName, argCount, *ctx))
        {
            return;
        }
        require(runtimeTypes::klass::SignatureUtils::extractSimpleName(callName), modifier,
                found.definingClassName, ctx, ip);
    }

    void JitMethodAccess::requireStatic(const std::string& qualifiedName, size_t argCount, JitContext* ctx,
                                        size_t ip)
    {
        const std::string owner = JitCallerClass::ofFunction(qualifiedName);
        if (owner.empty() || !ctx->environment)
        {
            return;
        }
        const std::string name = qualifiedName.substr(owner.size() + 2);
        const std::string simpleName = name.substr(0, name.find_first_of("/$"));
        auto classDef = ctx->environment->getClassRegistry()->findClass(owner);
        auto method = classDef ? classDef->findStaticMethod(simpleName, argCount) : nullptr;
        if (method && method->getAccessModifier() != AccessModifier::PUBLIC)
        {
            require(simpleName, method->getAccessModifier(), owner, ctx, ip);
        }
    }
}
