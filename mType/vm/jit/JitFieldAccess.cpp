#include "JitFieldAccess.hpp"
#include "JitContext.hpp"
#include "../bytecode/BytecodeProgram.hpp"
#include "../runtime/utils/ErrorLocationHelper.hpp"
#include "../runtime/utils/FinalFieldStore.hpp"
#include "../../environment/Environment.hpp"
#include "../../environment/registry/ClassDefinition.hpp"
#include "../../environment/registry/ClassRegistry.hpp"
#include "../../errors/AccessViolationException.hpp"
#include "../../errors/FieldNotFoundException.hpp"
#include "../../errors/RuntimeException.hpp"
#include "../../types/TypeConversionUtils.hpp"
#include "../../value/ObjectInstance.hpp"
#include "../../value/ValueObject.hpp"

namespace vm::jit
{
    using runtime::utils::FieldBinding;

    namespace
    {
        // The class whose code is running. Inside a JIT-inlined callee body
        // that is the callee's owner class, not the outer function's:
        // emitInlineCalleeBody bumps inlinedCallingClassDepth and writes the
        // owner's c-string into inlinedCallingClassNames.
        std::string callingClass(const JitContext& ctx)
        {
            if (ctx.inlinedCallingClassDepth == 0)
            {
                return ctx.callingClassName;
            }
            const char* top = ctx.inlinedCallingClassNames[ctx.inlinedCallingClassDepth - 1];
            return top ? top : "";
        }

        bool isSubclassOf(const std::string& className, const std::string& ancestor, const JitContext& ctx)
        {
            if (className.empty() || !ctx.environment)
            {
                return false;
            }
            auto registry = ctx.environment->getClassRegistry();
            auto current = registry->findClass(className);
            while (current && current->hasParentClass())
            {
                const std::string parent =
                    ::types::TypeConversionUtils::extractBaseTypeName(current->getParentClassName());
                if (parent == ancestor)
                {
                    return true;
                }
                current = registry->findClass(parent);
            }
            return false;
        }

        // MYT-719: the interpreter's error, with this site's location.
        FieldBinding required(FieldBinding field, const std::string& fieldName, const std::string& className,
                              const JitContext& ctx, size_t ip)
        {
            if (!field)
            {
                const auto* loc = ctx.program->getSourceLocation(ip);
                throw errors::FieldNotFoundException(fieldName, className,
                    loc ? errors::SourceLocation(loc->filename, loc->line, loc->column) : errors::SourceLocation());
            }
            return field;
        }
    }

    FieldBinding JitFieldAccess::bind(const runtimeTypes::klass::ObjectInstance& instance,
                                      const std::string& fieldName, JitContext* ctx, size_t ip)
    {
        const auto& instruction = ctx->program->getInstructions()[ip];
        return required(FieldBinding::resolve(instance, fieldName,
                                              FieldBinding::declaringClass(*ctx->program, instruction)),
                        fieldName, instance.getClassDefinitionRaw()->getName(), *ctx, ip);
    }

    FieldBinding JitFieldAccess::bind(const value::ValueObject& object, const std::string& fieldName,
                                      JitContext* ctx, size_t ip)
    {
        return required(FieldBinding::resolve(object, fieldName), fieldName, object.getClassName(), *ctx, ip);
    }

    void JitFieldAccess::requireAccess(const FieldBinding& field, const std::string& fieldName, JitContext* ctx)
    {
        if (field.isPublic())
        {
            return;
        }
        const auto modifier = field.definition->getAccessModifier();
        const std::string caller = callingClass(*ctx);
        const std::string& owner = field.owner->getName();
        if (caller == owner || (modifier != ast::AccessModifier::PRIVATE && isSubclassOf(caller, owner, *ctx)))
        {
            return;
        }
        throw errors::AccessViolationException(fieldName, "field", modifier, owner,
                                               caller.empty() ? "global scope" : caller, errors::SourceLocation());
    }

    void JitFieldAccess::throwFinalStore(const std::string& fieldName, JitContext* ctx, size_t ip)
    {
        runtime::utils::ErrorLocationHelper::throwErrorAt<errors::RuntimeException>(
            ctx->program, ip, runtime::utils::finalField::message(fieldName));
    }

    void JitFieldAccess::requireStore(const FieldBinding& field, const std::string& fieldName, bool reassignsFinal,
                                      JitContext* ctx, size_t ip)
    {
        if (reassignsFinal)
        {
            throwFinalStore(fieldName, ctx, ip);
        }
        requireAccess(field, fieldName, ctx);
    }
}
