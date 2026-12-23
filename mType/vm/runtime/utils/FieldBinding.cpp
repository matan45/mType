#include "FieldBinding.hpp"
#include "FinalFieldStore.hpp"
#include "../../../constants/StdlibContract.hpp"
#include "../../../value/ObjectInstance.hpp"
#include "../../../value/ValueObject.hpp"
#include "../../../value/ValueShim.hpp"
#include <utility>

namespace vm::runtime::utils
{
    using bytecode::OpCode;
    using runtimeTypes::klass::ClassDefinition;

    namespace
    {
        // The nearest class from `start` up that declares the field.
        const ClassDefinition* declaringAncestor(const ClassDefinition* start, const std::string& fieldName)
        {
            while (start && !start->getField(fieldName))
            {
                // The hierarchy holds its classes: the raw pointer stays valid.
                start = start->getParentClass().get();
            }
            return start;
        }
    }

    const std::string* FieldBinding::declaringClass(const bytecode::BytecodeProgram& program,
                                                    const bytecode::BytecodeProgram::Instruction& instruction)
    {
        size_t operand = 1;  // [name, class]
        switch (instruction.opcode)
        {
            case OpCode::GET_FIELD_TYPED:
            case OpCode::SET_FIELD_TYPED: operand = 0; break;  // [class, name]
            case OpCode::LOAD_GET_FIELD:  operand = 2; break;  // [local slot, name, class]
            default: break;
        }
        return instruction.numOperands() > operand
            ? &program.getConstantPool().getString(instruction.inlineOperands[operand]) : nullptr;
    }

    FieldBinding FieldBinding::resolve(const runtimeTypes::klass::ObjectInstance& instance,
                                       const std::string& fieldName, const std::string* declaringClass)
    {
        const ClassDefinition* runtimeClass = instance.getClassDefinitionRaw();
        const ClassDefinition* from = declaringClass ? runtimeClass : nullptr;
        while (from && from->getName() != *declaringClass)
        {
            from = from->getParentClass().get();
        }
        const ClassDefinition* owner = declaringAncestor(from, fieldName);
        if (!owner)
        {
            owner = declaringAncestor(runtimeClass, fieldName);
        }
        if (!owner)
        {
            return {};
        }
        FieldBinding binding{owner->getField(fieldName), owner, SIZE_MAX};
        if (!binding.definition->isStatic())
        {
            binding.slot = owner->getOwnFieldIndex(fieldName);
        }
        return binding;
    }

    FieldBinding FieldBinding::resolve(const value::ValueObject& object, const std::string& fieldName)
    {
        const ClassDefinition* owner = object.getClassDefinitionRaw();
        auto definition = owner ? owner->getField(fieldName) : nullptr;
        if (!definition)
        {
            return {};
        }
        const size_t slot = definition->isStatic() ? SIZE_MAX : owner->getFieldIndex(fieldName);
        return {std::move(definition), owner, slot};
    }

    bool FieldBinding::isBoxPayload(const value::ValueObject& object, const std::string& fieldName)
    {
        return object.getPrimitiveTag() != value::PrimitiveTypeTag::NONE &&
               fieldName == ::constants::stdlib::box::VALUE;
    }

    value::Value FieldBinding::read(runtimeTypes::klass::ObjectInstance& instance) const
    {
        if (slot == SIZE_MAX)
        {
            return definition->getValue();
        }
        if (!instance.hasFieldVector())
        {
            instance.ensureFieldVector();
        }
        return instance.getFieldByIndex(slot);
    }

    void FieldBinding::write(runtimeTypes::klass::ObjectInstance& instance, const value::Value& value) const
    {
        if (slot == SIZE_MAX)
        {
            runtimeTypes::klass::ObjectInstance::setStaticField(*definition, value);
            return;
        }
        if (!instance.hasFieldVector())
        {
            instance.ensureFieldVector();
        }
        instance.setFieldByIndex(slot, value);
    }

    bool FieldBinding::storeWouldReassign(runtimeTypes::klass::ObjectInstance& instance) const
    {
        if (!definition->isFinal())
        {
            return false;
        }
        return slot == SIZE_MAX ? definition->isInitialized() : finalField::slotAssigned(instance, slot);
    }

    bool FieldBinding::storeWouldReassign(const value::ValueObject& object) const
    {
        if (!definition->isFinal())
        {
            return false;
        }
        return slot == SIZE_MAX ? definition->isInitialized() : !value::isVoid(object.getFieldByIndex(slot));
    }
}
