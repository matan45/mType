#pragma once
#include <memory>
#include <string>
#include "UnifiedType.hpp"
#include "../value/ParameterType.hpp"
#include "../value/ValueType.hpp"

namespace ast
{
    class GenericType;
}

namespace types
{
    /**
     * MYT-612: the type of a class or interface member as .mtc / .mtcLib
     * metadata records it: the declared type as written, without the `?`
     * (nullability is recorded on its own): "int", "Box", "Box<Int>",
     * "Box[]", "T". The writers recorded the value type's name ("object") for
     * every class-typed member, so code compiled against a library got no
     * class checks on them.
     *
     * The readers rebuild what registering the class from source gives
     * (ClassRegistrar, InterfaceRegistrar, TypeConversionBridge), so a loaded
     * definition and a source one check alike. A record without a class
     * (written before MYT-612: "object", "array", "lambda") reads as untyped.
     */
    class RecordedType
    {
    public:
        // The string to record for a member declared as `declared` (null when
        // the member has no declared type), with value type `fallback`.
        static std::string of(const ast::GenericType* declared, value::ValueType fallback);

        // The member's value type, as FieldNode / MethodNode give it.
        static value::ValueType valueType(const std::string& recorded);

        // A parameter's type, as ClassRegistrar::resolveMethodParameterType
        // gives it (the class name kept, arrays in their precise form).
        static value::ParameterType parameterType(const std::string& recorded);

        // The member's unified type, as TypeConversionBridge::toUnifiedType
        // gives it; nullptr for an untyped record.
        static UnifiedTypePtr unifiedType(const std::string& recorded);

        // Whether the record names a type (not an untyped pre-MYT-612 one).
        static bool isTyped(const std::string& recorded);
    };
}
