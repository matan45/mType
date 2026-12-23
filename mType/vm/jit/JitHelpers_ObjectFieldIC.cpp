#include "JitHelpers.hpp"
#include "JitFieldAccess.hpp"
#include "ic/InlineCacheTable.hpp"
#include "../../value/ValueShim.hpp"
#include "../../errors/NullPointerException.hpp"
#include "../../errors/RuntimeException.hpp"
#include "../runtime/VirtualMachine.hpp"
#include "../runtime/utils/BoxingUtils.hpp"
#include "../runtime/utils/ErrorLocationHelper.hpp"
#include "../runtime/utils/FieldBinding.hpp"
#include "../runtime/utils/FinalFieldStore.hpp"
#include "../runtime/utils/NullAccessMessages.hpp"
#include "../runtime/utils/NullCheckUtils.hpp"
#include "../bytecode/BytecodeProgram.hpp"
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

        // By reference: `object` keeps it alive, and `dest` is written last.
        const auto& valueObj = *value::asValueObject(*object);
        const auto* classDef = valueObj.getClassDefinitionRaw();
        FieldInlineCache* cache = ctx->icTable ? &ctx->icTable->getFieldIC(ctx->program->siteKey(bytecodeOffset)) : nullptr;
        if (const FieldICEntry* entry = cache ? cache->lookup(classDef) : nullptr)
        {
            *dest = value::Value(valueObj.getFieldByIndex(entry->fieldIndex));
            return true;
        }

        const std::string& fieldName =
            ctx->program->getConstantPool().getString(fieldNameIndex);
        const auto field = JitFieldAccess::bind(valueObj, fieldName, ctx, bytecodeOffset);
        if (!vm::runtime::utils::FieldBinding::isBoxPayload(valueObj, fieldName))
            JitFieldAccess::requireAccess(field, fieldName, ctx, bytecodeOffset);
        if (cache && field.slot != SIZE_MAX)
            cache->addEntry(classDef, field.slot);
        *dest = valueObj.getFieldValue(fieldName);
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

        const auto field = JitFieldAccess::bind(*instance, fieldName, ctx, bytecodeOffset);
        JitFieldAccess::requireAccess(field, fieldName, ctx, bytecodeOffset);

        *dest = field.read(*instance);

        if (cache.state != ICState::MEGAMORPHIC && field.slot != SIZE_MAX)
            cache.addEntry(classDef, field.slot);
        return true;
    }

    // MYT-611: a field access whose receiver is null or not an object, as the
    // interpreter reports it (ObjectExecutor::throwNotAnObject). Null is
    // checked whatever the compiler marked: an unassigned field is null.
    static void checkFieldReceiver(const value::Value& object, JitContext* ctx, size_t ip,
                                   uint32_t fieldNameIndex, bool isSet)
    {
        using vm::runtime::utils::ErrorLocationHelper;
        if (vm::runtime::utils::isNullValue(object))
        {
            ErrorLocationHelper::throwUserExceptionAt(
                ctx->program, ip, ctx->vm ? ctx->vm->getEnvironment() : nullptr, "NullPointerException",
                vm::runtime::utils::NullAccessMessages::field(
                    ctx->program->getInstructions()[ip],
                    ctx->program->getConstantPool().getString(fieldNameIndex), isSet));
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

        const auto field = JitFieldAccess::bind(*instance, fieldName, ctx, bytecodeOffset);
        JitFieldAccess::requireAccess(field, fieldName, ctx, bytecodeOffset);

        *dest = field.read(*instance);
    }

    // Any other receiver: a raw primitive (boxed first, as the interpreter
    // does), a value object, or the interpreter's error for null and for a
    // value that is not an object.
    static void getFieldFromOtherReceiver(value::Value* dest, const value::Value* object,
                                          JitContext* ctx, size_t bytecodeOffset,
                                          uint32_t fieldNameIndex)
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
        checkFieldReceiver(*object, ctx, bytecodeOffset, fieldNameIndex, /*isSet=*/false);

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
                             uint32_t fieldNameIndex)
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
                getFieldFromOtherReceiver(dest, object, ctx, bytecodeOffset, fieldNameIndex);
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
                                      JitContext* ctx, size_t bytecodeOffset,
                                      uint32_t fieldNameIndex)
    {
        using namespace vm::jit::ic;
        if (!value::isValueObject(*object))
            return false;

        const auto& valueObj = *value::asValueObject(*object);
        const std::string& fieldName =
            ctx->program->getConstantPool().getString(fieldNameIndex);
        FieldInlineCache* cache = ctx->icTable ? &ctx->icTable->getFieldIC(ctx->program->siteKey(bytecodeOffset)) : nullptr;
        const FieldICEntry* entry = cache ? cache->lookup(valueObj.getClassDefinitionRaw()) : nullptr;
        if (!entry || entry->isFinal)
        {
            const auto field = JitFieldAccess::bind(valueObj, fieldName, ctx, bytecodeOffset);
            JitFieldAccess::requireStore(field, fieldName, field.storeWouldReassign(valueObj), ctx, bytecodeOffset);
            if (cache && field.slot != SIZE_MAX)
                cache->addEntry(valueObj.getClassDefinitionRaw(), field.slot, field.definition->isFinal());
        }
        auto copy = valueObj.deepCopy();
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
                    JitFieldAccess::throwFinalStore(
                        ctx->program->getConstantPool().getString(fieldNameIndex), ctx, bytecodeOffset);
                instance->setFieldByIndex(entry->fieldIndex, *newValue);
                *destValue = *newValue;
                return true;
            }
        }

        const std::string& fieldName =
            ctx->program->getConstantPool().getString(fieldNameIndex);

        // MYT-632: the interpreter's rule and order (ObjectExecutor::handleSetField):
        // the final check, then the access check.
        const auto field = JitFieldAccess::bind(*instance, fieldName, ctx, bytecodeOffset);
        JitFieldAccess::requireStore(field, fieldName, field.storeWouldReassign(*instance), ctx, bytecodeOffset);

        // The operands may alias the receiver's slot: the instance is written first.
        const bool isFinal = field.definition->isFinal();
        field.write(*instance, *newValue);
        *destValue = *newValue;

        if (cache.state != ICState::MEGAMORPHIC && field.slot != SIZE_MAX)
            cache.addEntry(classDef, field.slot, isFinal);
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

        const auto field = JitFieldAccess::bind(*instance, fieldName, ctx, bytecodeOffset);
        JitFieldAccess::requireStore(field, fieldName, field.storeWouldReassign(*instance), ctx, bytecodeOffset);

        field.write(*instance, *newValue);
        *destValue = *newValue;
    }

    int64_t jit_set_field_ic(value::Value* destValue, const value::Value* object,
                             const value::Value* newValue,
                             JitContext* ctx, size_t bytecodeOffset,
                             uint32_t fieldNameIndex)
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
            checkFieldReceiver(*object, ctx, bytecodeOffset, fieldNameIndex, /*isSet=*/true);
            setFieldOnValueObject(destValue, object, newValue, ctx, bytecodeOffset, fieldNameIndex);
            return kJitOk;
        }
        catch (...)
        {
            ctx->pendingException = std::current_exception();
            return kJitFault;
        }
    }
}
