#include "ObjectExecutor.hpp"
#include "../utils/ErrorLocationHelper.hpp"
#include "../utils/BoxingUtils.hpp"
#include "../utils/NullAccessMessages.hpp"
#include "../../../constants/StdlibContract.hpp"

using vm::runtime::utils::autoBoxPrimitive;

namespace vm::runtime
{
    namespace stdlib = ::constants::stdlib;

    void ObjectExecutor::throwNotAnObject(const bytecode::BytecodeProgram::Instruction& instr,
                                          const value::Value& receiver, const std::string& fieldName,
                                          const char* opName, bool isSet) const {
        if (utils::isNullValue(receiver)) {
            utils::ErrorLocationHelper::throwUserException(
                context, environment, "NullPointerException",
                utils::NullAccessMessages::field(instr, fieldName, isSet));
        }
        utils::ErrorLocationHelper::throwRuntimeError(context, std::string(opName) + " requires an object instance");
    }

    void ObjectExecutor::handleGetFieldTyped(const bytecode::BytecodeProgram::Instruction& instr) {
        // MYT-212: class-targeted field read. Operands: [classNameIndex, fieldNameIndex].
        if (instr.numOperands() < 2) {
            utils::ErrorLocationHelper::throwRuntimeError(context, "GET_FIELD_TYPED requires 2 operands");
        }

        const std::string& fieldName = context.program->getConstantPool().getString(instr.inlineOperands[1]);
        value::Value objectValue = context.stackManager->pop();

        if (value::isInt(objectValue) ||
            value::isFloat(objectValue) ||
            value::isBool(objectValue) ||
            value::isAnyString(objectValue)) {
            objectValue = autoBoxPrimitive(objectValue, environment);
        }

        utils::checkNullReceiver(instr, objectValue, context, environment, "access field", fieldName);

        // MYT-225: value-class receivers (e.g. `other.x` where `other` is a
        // value-class parameter) appear with tag VALUE_OBJECT, not OBJECT.
        // Resolve directly through the value object's own class — value classes
        // cannot extend, so the static-binding hierarchy walk is moot.
        if (value::isValueObject(objectValue)) {
            auto valueObj = value::asValueObject(objectValue);
            auto classDef = valueObj->getClassDefinition();
            auto fieldDef = classDef ? classDef->getField(fieldName) : nullptr;
            if (!fieldDef) {
                throw errors::FieldNotFoundException(fieldName, valueObj->getClassName());
            }

            if (!utils::FieldBinding::isBoxPayload(*valueObj, fieldName)) {
                auto fieldOwnerClass = classDef->getFieldOwnerInHierarchy(fieldName, classDef);
                std::string targetClassName = fieldOwnerClass ? fieldOwnerClass->getName() : classDef->getName();
                auto accessContext = createAccessContext(targetClassName, false);
                validation::AccessValidator::validateFieldAccess(fieldName, fieldDef->getAccessModifier(), accessContext);
            }

            context.stackManager->push(valueObj->getFieldValue(fieldName));
            return;
        }

        if (!value::isAnyObject(objectValue)) {
            throwNotAnObject(instr, objectValue, fieldName, "GET_FIELD_TYPED", false);
        }

        auto* instance = value::asObjectInstanceRaw(objectValue);

        // Static binding: a Parent-typed receiver sees Parent's slot, even when
        // the runtime instance is a Child that shadows the field.
        const auto field = bindField(instr, *instance, fieldName);
        auto accessContext = createAccessContext(field.owner->getName(), false);
        validation::AccessValidator::validateFieldAccess(fieldName, field.definition->getAccessModifier(), accessContext);
        context.stackManager->push(field.read(*instance));
    }

    void ObjectExecutor::handleSetFieldTyped(const bytecode::BytecodeProgram::Instruction& instr) {
        // MYT-212: class-targeted field write. Operands: [classNameIndex, fieldNameIndex].
        // Stack (top→bottom): newValue, receiver — same convention as SET_FIELD.
        if (instr.numOperands() < 2) {
            utils::ErrorLocationHelper::throwRuntimeError(context, "SET_FIELD_TYPED requires 2 operands");
        }

        const std::string& fieldName = context.program->getConstantPool().getString(instr.inlineOperands[1]);
        value::Value newValue = context.stackManager->pop();
        value::Value objectValue = context.stackManager->pop();

        utils::checkNullReceiver(instr, objectValue, context, environment, "set field", fieldName);

        // MYT-225: value-class receivers — deep copy before mutation for value
        // semantics. Mirrors handleSetField's value-object branch plus the
        // instance-final guard from the reference-class path below.
        if (value::isValueObject(objectValue)) {
            auto valueObj = value::asValueObject(objectValue);
            auto copy = valueObj->deepCopy();
            auto classDef = copy->getClassDefinition();
            auto fieldDef = classDef ? classDef->getField(fieldName) : nullptr;
            if (!fieldDef) {
                throw errors::FieldNotFoundException(fieldName, copy->getClassName());
            }

            if (fieldDef->isFinal() && !fieldDef->isStatic()) {
                size_t finalSlot = classDef->getOwnFieldIndex(fieldName);
                if (finalSlot != SIZE_MAX &&
                    !value::isVoid(copy->getFieldByIndex(finalSlot))) {
                    utils::ErrorLocationHelper::throwRuntimeError(context,
                        "Cannot assign to final field '" + fieldName + "'");
                }
            }

            auto fieldOwnerClass = classDef->getFieldOwnerInHierarchy(fieldName, classDef);
            std::string targetClassName = fieldOwnerClass ? fieldOwnerClass->getName() : classDef->getName();
            auto accessContext = createAccessContext(targetClassName, true);
            validation::AccessValidator::validateFieldAccess(fieldName, fieldDef->getAccessModifier(), accessContext);

            copy->setField(fieldName, newValue);
            context.stackManager->push(value::Value(copy));
            return;
        }

        if (!value::isAnyObject(objectValue)) {
            throwNotAnObject(instr, objectValue, fieldName, "SET_FIELD_TYPED", true);
        }

        auto* instance = value::asObjectInstanceRaw(objectValue);

        const auto field = bindField(instr, *instance, fieldName);
        // MYT-632: SET_FIELD's rule. An inline initializer is the slot's first
        // write and succeeds.
        if (field.storeWouldReassign(*instance)) {
            utils::ErrorLocationHelper::throwRuntimeError(context, utils::finalField::message(fieldName));
        }
        auto accessContext = createAccessContext(field.owner->getName(), true);
        validation::AccessValidator::validateFieldAccess(fieldName, field.definition->getAccessModifier(), accessContext);
        field.write(*instance, newValue);
        context.stackManager->push(newValue);
    }
}
