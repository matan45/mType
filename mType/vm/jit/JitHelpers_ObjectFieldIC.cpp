#include "JitHelpers.hpp"
#include "ic/InlineCacheTable.hpp"
#include "../../value/ValueShim.hpp"
#include "../../errors/AccessViolationException.hpp"
#include "../../errors/FieldNotFoundException.hpp"
#include "../../errors/NullPointerException.hpp"
#include "../../errors/RuntimeException.hpp"
#include "../runtime/VirtualMachine.hpp"
#include "../runtime/utils/BoxingUtils.hpp"
#include "../runtime/utils/ErrorLocationHelper.hpp"
#include "../runtime/utils/FinalFieldStore.hpp"
#include "../runtime/utils/NullCheckUtils.hpp"
#include "../bytecode/BytecodeProgram.hpp"
#include "../../environment/registry/ClassRegistry.hpp"
#include "../../environment/Environment.hpp"
#include "../../value/ObjectInstance.hpp"
#include "../../environment/registry/ClassDefinition.hpp"
#include "../../value/ValueObject.hpp"
#include <cstddef>
#include <cstdint>
#include <memory>

// GET_FIELD / SET_FIELD slow-path helpers with the field inline cache.
namespace vm::jit
{
    static void jitValidateFieldAccess(
        const std::string& fieldName,
        ast::AccessModifier modifier,
        const std::string& targetClassName,
        JitContext* ctx)
    {
        if (modifier == ast::AccessModifier::PUBLIC)
            return;

        // When the access fires inside a JIT-inlined callee body, the access
        // perspective is the callee's owner class, not the outer function's.
        // emitInlineCalleeBody bumps inlinedCallingClassDepth and writes the
        // callee's owner-class c-string into inlinedCallingClassNames; prefer
        // that override and fall back to callingClassName at depth 0.
        std::string callerStr;
        const std::string* callerPtr = nullptr;
        bool resolvedFromInlinedStack = false;
        if (ctx->inlinedCallingClassDepth > 0)
        {
            const char* top =
                ctx->inlinedCallingClassNames[ctx->inlinedCallingClassDepth - 1];
            callerStr.assign(top ? top : "");
            callerPtr = &callerStr;
            resolvedFromInlinedStack = true;
        }
        else
        {
            callerPtr = &ctx->callingClassName;
        }
        const std::string& caller = *callerPtr;
        bool isSameClass = (caller == targetClassName);

        if (modifier == ast::AccessModifier::PRIVATE)
        {
            if (!isSameClass)
            {
                std::string callingCtx = caller.empty() ? "global scope" : caller;
                throw errors::AccessViolationException(
                    fieldName, "field", modifier, targetClassName, callingCtx,
                    errors::SourceLocation());
            }
            return;
        }

        if (isSameClass)
            return;

        if (!caller.empty() && ctx->environment)
        {
            auto registry = ctx->environment->getClassRegistry();
            auto currentClass = registry->findClass(caller);
            while (currentClass && currentClass->hasParentClass())
            {
                std::string parentName = currentClass->getParentClassName();
                size_t gPos = parentName.find('<');
                if (gPos != std::string::npos)
                    parentName = parentName.substr(0, gPos);
                if (parentName == targetClassName)
                    return;
                currentClass = registry->findClass(parentName);
            }
        }

        std::string callingCtx = caller.empty() ? "global scope" : caller;
        throw errors::AccessViolationException(
            fieldName, "field", modifier, targetClassName, callingCtx,
            errors::SourceLocation());
    }

    // MYT-632: the interpreter's error, at this store.
    [[noreturn]] static void throwFinalFieldStore(JitContext* ctx, size_t ip, uint32_t fieldNameIndex)
    {
        vm::runtime::utils::ErrorLocationHelper::throwErrorAt<errors::RuntimeException>(
            ctx->program, ip,
            vm::runtime::utils::finalField::message(ctx->program->getConstantPool().getString(fieldNameIndex)));
    }

    // MYT-632: a store by name refuses a second store into a final field.
    // Returns the field's definition (null when the class has none).
    static std::shared_ptr<runtimeTypes::klass::FieldDefinition> requireFinalFieldUnassigned(
        runtimeTypes::klass::ObjectInstance* instance, const std::string& fieldName,
        JitContext* ctx, size_t ip, uint32_t fieldNameIndex)
    {
        auto fieldDef = instance->getField(fieldName);
        if (fieldDef && vm::runtime::utils::finalField::storeWouldReassign(*instance, *fieldDef, fieldName))
            throwFinalFieldStore(ctx, ip, fieldNameIndex);
        return fieldDef;
    }

    // Takes raw ObjectInstance* so STACK_OBJECT receivers (no shared_ptr) flow
    // through the same field-access path as OBJECT.
    static void validateFieldAccessIfNeeded(
        runtimeTypes::klass::ObjectInstance* instance,
        const std::string& fieldName,
        const runtimeTypes::klass::ClassDefinition* classDef,
        JitContext* ctx, size_t ip)
    {
        auto fieldDef = instance->getField(fieldName);
        if (!fieldDef)
        {
            // MYT-719: the interpreter's error; the store used to succeed.
            const auto* loc = ctx->program->getSourceLocation(ip);
            throw errors::FieldNotFoundException(fieldName, classDef->getName(),
                loc ? errors::SourceLocation(loc->filename, loc->line, loc->column) : errors::SourceLocation());
        }
        if (fieldDef->getAccessModifier() != ast::AccessModifier::PUBLIC)
        {
            auto ownerClass = instance->getClassDefinition()
                ->getFieldOwnerInHierarchy(fieldName, instance->getClassDefinition());
            std::string targetClass = ownerClass ? ownerClass->getName() : classDef->getName();
            jitValidateFieldAccess(fieldName, fieldDef->getAccessModifier(), targetClass, ctx);
        }
    }

    // Per-site field IC for ValueObject receivers. ValueObject shares
    // ClassDefinition identity with ObjectInstance, so the same FieldInlineCache
    // (shape → fieldIndex) serves both. IC hit avoids the
    // classDef->getFieldIndex(name) hash lookup that dominated the value-class
    // inlined hot path.
    static bool getFieldFromValueObject(value::Value* dest,
                                        const value::Value* object,
                                        JitContext* ctx,
                                        size_t bytecodeOffset,
                                        uint32_t fieldNameIndex)
    {
        if (!value::isValueObject(*object))
            return false;

        using namespace vm::jit::ic;

        auto valueObj = value::asValueObject(*object);
        auto* classDef = valueObj->getClassDefinition().get();

        if (ctx->icTable)
        {
            FieldInlineCache& cache = ctx->icTable->getFieldIC(ctx->program->siteKey(bytecodeOffset));
            if (cache.state == ICState::MONOMORPHIC ||
                cache.state == ICState::POLYMORPHIC)
            {
                const FieldICEntry* entry = cache.lookup(classDef);
                if (entry && entry->fieldIndex != SIZE_MAX &&
                    entry->fieldIndex < valueObj->getFieldCount())
                {
                    *dest = valueObj->getFieldByIndex(entry->fieldIndex);
                    return true;
                }
            }
        }

        const std::string& fieldName =
            ctx->program->getConstantPool().getString(fieldNameIndex);
        size_t fieldIndex = classDef->getFieldIndex(fieldName);
        if (fieldIndex != SIZE_MAX && fieldIndex < valueObj->getFieldCount())
        {
            *dest = valueObj->getFieldByIndex(fieldIndex);
        }
        else
        {
            *dest = valueObj->getFieldValue(fieldName);
        }

        if (ctx->icTable && fieldIndex != SIZE_MAX)
        {
            FieldInlineCache& cache = ctx->icTable->getFieldIC(ctx->program->siteKey(bytecodeOffset));
            if (cache.state != ICState::MEGAMORPHIC)
                cache.addEntry(classDef, fieldIndex);
        }
        return true;
    }

    // Receiver as raw ObjectInstance* (heap or stack-promoted).
    static bool getFieldICLookupOrFallback(
        value::Value* dest,
        runtimeTypes::klass::ObjectInstance* instance,
        const runtimeTypes::klass::ClassDefinition* classDef,
        JitContext* ctx, size_t bytecodeOffset,
        uint32_t fieldNameIndex)
    {
        using namespace vm::jit::ic;

        if (!ctx->icTable)
            return false;

        FieldInlineCache& cache = ctx->icTable->getFieldIC(ctx->program->siteKey(bytecodeOffset));

        if (cache.state == ICState::MONOMORPHIC ||
            cache.state == ICState::POLYMORPHIC)
        {
            const FieldICEntry* entry = cache.lookup(classDef);
            if (entry && entry->fieldIndex != SIZE_MAX)
            {
                if (!instance->hasFieldVector())
                    instance->ensureFieldVector();
                *dest = instance->getFieldByIndex(entry->fieldIndex);
                return true;
            }
        }

        const std::string& fieldName =
            ctx->program->getConstantPool().getString(fieldNameIndex);

        validateFieldAccessIfNeeded(instance, fieldName, classDef, ctx, bytecodeOffset);

        *dest = instance->getFieldValue(fieldName);

        if (cache.state != ICState::MEGAMORPHIC)
        {
            size_t fieldIndex = classDef->getFieldIndex(fieldName);
            if (fieldIndex != SIZE_MAX)
            {
                if (!instance->hasFieldVector())
                    instance->ensureFieldVector();
                cache.addEntry(classDef, fieldIndex);
            }
        }
        return true;
    }

    // MYT-611: a field access whose receiver is null or not an object, as the
    // interpreter reports it (utils::checkNullReceiver, then
    // ObjectExecutor::handleGetField / handleSetField).
    static void checkFieldReceiver(const value::Value& object, JitContext* ctx, size_t ip,
                                   uint32_t fieldNameIndex, uint8_t flags, bool isSet)
    {
        using vm::runtime::utils::ErrorLocationHelper;
        if (!(flags & bytecode::BytecodeProgram::INSTR_FLAG_NONNULL_RECEIVER) &&
            vm::runtime::utils::isNullValue(object))
        {
            const std::string& fieldName = ctx->program->getConstantPool().getString(fieldNameIndex);
            ErrorLocationHelper::throwUserExceptionAt(
                ctx->program, ip, ctx->vm ? ctx->vm->getEnvironment() : nullptr, "NullPointerException",
                std::string("Cannot ") + (isSet ? "set field" : "access field") + " '" + fieldName +
                    "' on null object");
        }
        if (value::isValueObject(object) || value::isAnyObject(object))
            return;
        const auto opcode = ctx->program->getInstructions()[ip].opcode;
        const bool typed = opcode == bytecode::OpCode::GET_FIELD_TYPED ||
                           opcode == bytecode::OpCode::SET_FIELD_TYPED;
        ErrorLocationHelper::throwErrorAt<errors::RuntimeException>(
            ctx->program, ip,
            std::string(isSet ? "SET_FIELD" : "GET_FIELD") + (typed ? "_TYPED" : "") +
                " requires an object instance");
    }

    // Receiver is an ObjectInstance (heap or stack-promoted).
    static void getFieldFromInstance(value::Value* dest, const value::Value* object,
                                     JitContext* ctx, size_t bytecodeOffset,
                                     uint32_t fieldNameIndex)
    {
        auto* instance = value::asObjectInstanceRaw(*object);
        const auto* classDef = instance->getClassDefinitionRaw();

        if (getFieldICLookupOrFallback(dest, instance, classDef, ctx,
                                        bytecodeOffset, fieldNameIndex))
            return;

        const std::string& fieldName =
            ctx->program->getConstantPool().getString(fieldNameIndex);

        validateFieldAccessIfNeeded(instance, fieldName, classDef, ctx, bytecodeOffset);

        *dest = instance->getFieldValue(fieldName);
    }

    // Any other receiver: a raw primitive (boxed first, as the interpreter
    // does), a value object, or the interpreter's error for null and for a
    // value that is not an object.
    static void getFieldFromOtherReceiver(value::Value* dest, const value::Value* object,
                                          JitContext* ctx, size_t bytecodeOffset,
                                          uint32_t fieldNameIndex, uint8_t flags)
    {
        value::Value boxed;
        if (value::isInt(*object) || value::isFloat(*object) ||
            value::isBool(*object) || value::isAnyString(*object))
        {
            if (auto env = ctx->vm ? ctx->vm->getEnvironment() : nullptr)
            {
                boxed = vm::runtime::utils::autoBoxPrimitive(*object, env);
                object = &boxed;
            }
        }
        checkFieldReceiver(*object, ctx, bytecodeOffset, fieldNameIndex, flags, /*isSet=*/false);

        if (getFieldFromValueObject(dest, object, ctx, bytecodeOffset, fieldNameIndex))
            return;
        getFieldFromInstance(dest, object, ctx, bytecodeOffset, fieldNameIndex);
    }

    // The receiver's class has a cached field index at this site, or nullptr.
    // The hit path of both helpers: nothing on it throws, so it runs before
    // their try blocks and costs what it did before they returned a status.
    static const ic::FieldICEntry* cachedFieldEntry(const value::Value* object, JitContext* ctx,
                                                    size_t bytecodeOffset)
    {
        using namespace vm::jit::ic;
        if (!ctx->icTable || !value::isAnyObject(*object))
            return nullptr;
        FieldInlineCache& cache = ctx->icTable->getFieldIC(ctx->program->siteKey(bytecodeOffset));
        if (cache.state != ICState::MONOMORPHIC && cache.state != ICState::POLYMORPHIC)
            return nullptr;
        const FieldICEntry* entry =
            cache.lookup(value::asObjectInstanceRaw(*object)->getClassDefinitionRaw());
        return (entry && entry->fieldIndex != SIZE_MAX) ? entry : nullptr;
    }

    int64_t jit_get_field_ic(value::Value* dest, const value::Value* object,
                             JitContext* ctx, size_t bytecodeOffset,
                             uint32_t fieldNameIndex, uint8_t flags)
    {
        if (const auto* entry = cachedFieldEntry(object, ctx, bytecodeOffset))
        {
            auto* instance = value::asObjectInstanceRaw(*object);
            if (!instance->hasFieldVector())
                instance->ensureFieldVector();
            *dest = instance->getFieldByIndex(entry->fieldIndex);
            return kJitOk;
        }
        if (ctx->pendingException)
            return kJitFault;
        try
        {
            if (value::isAnyObject(*object))
                getFieldFromInstance(dest, object, ctx, bytecodeOffset, fieldNameIndex);
            else
                getFieldFromOtherReceiver(dest, object, ctx, bytecodeOffset, fieldNameIndex, flags);
            return kJitOk;
        }
        catch (...)
        {
            ctx->pendingException = std::current_exception();
            return kJitFault;
        }
    }

    static bool setFieldOnValueObject(value::Value* destValue,
                                      const value::Value* object,
                                      const value::Value* newValue,
                                      JitContext* ctx,
                                      uint32_t fieldNameIndex)
    {
        if (!value::isValueObject(*object))
            return false;

        auto valueObj = value::asValueObject(*object);
        auto copy = valueObj->deepCopy();
        const std::string& fieldName =
            ctx->program->getConstantPool().getString(fieldNameIndex);
        copy->setField(fieldName, *newValue);
        // MYT-612: the result is the changed copy, as the interpreter's
        // SET_FIELD pushes it; the compiler stores it back where the value
        // object came from (ValueFieldWriteBack). destValue is the receiver's
        // slot, so the receiver's reference is released here.
        *destValue = value::Value(std::move(copy));
        return true;
    }

    // Receiver as raw ObjectInstance* (heap or stack-promoted).
    static bool setFieldICLookupOrFallback(
        value::Value* destValue,
        runtimeTypes::klass::ObjectInstance* instance,
        const runtimeTypes::klass::ClassDefinition* classDef,
        const value::Value* newValue,
        JitContext* ctx, size_t bytecodeOffset,
        uint32_t fieldNameIndex)
    {
        using namespace vm::jit::ic;

        if (!ctx->icTable)
            return false;

        FieldInlineCache& cache = ctx->icTable->getFieldIC(ctx->program->siteKey(bytecodeOffset));

        if (cache.state == ICState::MONOMORPHIC ||
            cache.state == ICState::POLYMORPHIC)
        {
            const FieldICEntry* entry = cache.lookup(classDef);
            if (entry && entry->fieldIndex != SIZE_MAX)
            {
                if (!instance->hasFieldVector())
                    instance->ensureFieldVector();
                if (entry->isFinal && vm::runtime::utils::finalField::slotAssigned(*instance, entry->fieldIndex))
                    throwFinalFieldStore(ctx, bytecodeOffset, fieldNameIndex);
                instance->setFieldByIndex(entry->fieldIndex, *newValue);
                *destValue = *newValue;
                return true;
            }
        }

        const std::string& fieldName =
            ctx->program->getConstantPool().getString(fieldNameIndex);

        // MYT-632: the interpreter's rule and order (ObjectExecutor::handleSetField):
        // the final check, then the access check.
        const auto fieldDef = requireFinalFieldUnassigned(instance, fieldName, ctx, bytecodeOffset, fieldNameIndex);
        const bool isFinal = fieldDef && fieldDef->isFinal();
        validateFieldAccessIfNeeded(instance, fieldName, classDef, ctx, bytecodeOffset);

        instance->setField(fieldName, *newValue);
        *destValue = *newValue;

        if (cache.state != ICState::MEGAMORPHIC && !(fieldDef && fieldDef->isStatic()))
        {
            size_t fieldIndex = classDef->getFieldIndex(fieldName);
            if (fieldIndex != SIZE_MAX)
            {
                if (!instance->hasFieldVector())
                    instance->ensureFieldVector();
                cache.addEntry(classDef, fieldIndex, isFinal);
            }
        }
        return true;
    }

    // Receiver is an ObjectInstance (heap or stack-promoted).
    static void setFieldOnInstance(value::Value* destValue, const value::Value* object,
                                   const value::Value* newValue,
                                   JitContext* ctx, size_t bytecodeOffset,
                                   uint32_t fieldNameIndex)
    {
        auto* instance = value::asObjectInstanceRaw(*object);
        const auto* classDef = instance->getClassDefinitionRaw();

        if (setFieldICLookupOrFallback(destValue, instance, classDef, newValue,
                                        ctx, bytecodeOffset, fieldNameIndex))
            return;

        // No inline-cache table: the same checks as the miss path above.
        const std::string& fieldName =
            ctx->program->getConstantPool().getString(fieldNameIndex);

        requireFinalFieldUnassigned(instance, fieldName, ctx, bytecodeOffset, fieldNameIndex);
        validateFieldAccessIfNeeded(instance, fieldName, classDef, ctx, bytecodeOffset);

        instance->setField(fieldName, *newValue);
        *destValue = *newValue;
    }

    int64_t jit_set_field_ic(value::Value* destValue, const value::Value* object,
                             const value::Value* newValue,
                             JitContext* ctx, size_t bytecodeOffset,
                             uint32_t fieldNameIndex, uint8_t flags)
    {
        // MYT-632: a final entry's check can throw: it takes the path below.
        const auto* entry = cachedFieldEntry(object, ctx, bytecodeOffset);
        if (entry && !entry->isFinal)
        {
            auto* instance = value::asObjectInstanceRaw(*object);
            if (!instance->hasFieldVector())
                instance->ensureFieldVector();
            // The slot overwrite is last: destValue may be the receiver's slot.
            instance->setFieldByIndex(entry->fieldIndex, *newValue);
            *destValue = *newValue;
            return kJitOk;
        }
        if (ctx->pendingException)
            return kJitFault;
        try
        {
            if (value::isAnyObject(*object))
            {
                setFieldOnInstance(destValue, object, newValue, ctx, bytecodeOffset, fieldNameIndex);
                return kJitOk;
            }
            checkFieldReceiver(*object, ctx, bytecodeOffset, fieldNameIndex, flags, /*isSet=*/true);
            setFieldOnValueObject(destValue, object, newValue, ctx, fieldNameIndex);
            return kJitOk;
        }
        catch (...)
        {
            ctx->pendingException = std::current_exception();
            return kJitFault;
        }
    }
}
