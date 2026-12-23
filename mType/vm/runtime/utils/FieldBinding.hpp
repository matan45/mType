#pragma once
#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include "../../bytecode/BytecodeProgram.hpp"
#include "../../../environment/registry/ClassDefinition.hpp"
#include "../../../environment/registry/FieldDefinition.hpp"
#include "../../../value/ValueType.hpp"

namespace runtimeTypes::klass { class ObjectInstance; }
namespace value { class ValueObject; }

namespace vm::runtime::utils
{
    /**
     * The field a field instruction means on an object of one class.
     *
     * A field a subclass redeclares is a second field with its own slot, so a
     * name alone is not enough: `this.n` in the parent's code is the parent's
     * n. The compiler adds the class that declares the field to the
     * instruction when the receiver's static type is known; without it (Object,
     * a type parameter, bytecode of an older compiler) the most derived field
     * of that name is meant. Both tiers and their inline caches bind here.
     */
    struct FieldBinding
    {
        std::shared_ptr<runtimeTypes::klass::FieldDefinition> definition;  // null: no such field
        const runtimeTypes::klass::ClassDefinition* owner = nullptr;       // the class that declares it
        size_t slot = SIZE_MAX;                                            // SIZE_MAX for a static field

        explicit operator bool() const { return definition != nullptr; }

        // The declaring class `instruction` names, or null.
        static const std::string* declaringClass(const bytecode::BytecodeProgram& program,
                                                 const bytecode::BytecodeProgram::Instruction& instruction);

        // `declaringClass` may be null, or a class the object is not an
        // instance of: the most derived field then.
        static FieldBinding resolve(const runtimeTypes::klass::ObjectInstance& instance,
                                    const std::string& fieldName, const std::string* declaringClass);

        // On a value object: a value class extends nothing, so the name alone.
        static FieldBinding resolve(const value::ValueObject& object, const std::string& fieldName);

        // The payload of a boxed primitive (Int, Float, Bool, String): private,
        // but read without an access check, as the raw primitive has none.
        static bool isBoxPayload(const value::ValueObject& object, const std::string& fieldName);

        // Whether the access is checked at all, before the caller's class is looked up.
        bool isPublic() const { return definition->getAccessModifier() == ast::AccessModifier::PUBLIC; }

        // Of a bound field (definition is not null).
        value::Value read(runtimeTypes::klass::ObjectInstance& instance) const;
        void write(runtimeTypes::klass::ObjectInstance& instance, const value::Value& value) const;

        // MYT-632: a store would replace the value of a final field.
        bool storeWouldReassign(runtimeTypes::klass::ObjectInstance& instance) const;
        bool storeWouldReassign(const value::ValueObject& object) const;
    };
}
