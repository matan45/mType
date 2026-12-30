#include "JitFieldAccess.hpp"
#include "JitCallerClass.hpp"
#include "JitContext.hpp"
#include "../bytecode/BytecodeProgram.hpp"
#include "../runtime/utils/ErrorLocationHelper.hpp"
#include "../runtime/utils/FinalFieldStore.hpp"
#include "../../environment/registry/ClassDefinition.hpp"
#include "../../errors/AccessViolationException.hpp"
#include "../../errors/FieldNotFoundException.hpp"
#include "../../errors/RuntimeException.hpp"
#include "../../value/ObjectInstance.hpp"
#include "../../value/ValueObject.hpp"

namespace vm::jit
{
    using runtime::utils::FieldBinding;

    namespace
    {
        // MYT-719: the interpreter's error, with this site's location.
        FieldBinding required(FieldBinding field, const std::string& fieldName, const std::string& className,
                              const JitContext& ctx, size_t ip)
        {
            if (!field)
            {
                throw errors::FieldNotFoundException(fieldName, className, JitCallerClass::locationOf(ctx, ip));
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

    void JitFieldAccess::requireAccess(const FieldBinding& field, const std::string& fieldName, JitContext* ctx,
                                       size_t ip)
    {
        // The compiler emits INLINE_GET_FIELD for reads it allows itself (a
        // for-each reads ArrayList's private fields); the interpreter does not
        // check it either.
        if (field.isPublic() ||
            ctx->program->getInstructions()[ip].opcode == bytecode::OpCode::INLINE_GET_FIELD)
        {
            return;
        }
        const std::string& owner = field.owner->getName();
        if (JitCallerClass::is(*ctx, owner)) return;

        const auto modifier = field.definition->getAccessModifier();
        const std::string caller = JitCallerClass::of(*ctx);
        if (modifier != ast::AccessModifier::PRIVATE && JitCallerClass::isSubclassOf(caller, owner, *ctx))
        {
            return;
        }
        throw errors::AccessViolationException(fieldName, "field", modifier, owner,
                                               caller.empty() ? "global scope" : caller, JitCallerClass::locationOf(*ctx, ip));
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
        requireAccess(field, fieldName, ctx, ip);
    }
}
