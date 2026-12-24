#pragma once
#include <string>
#include <vector>
#include "SupertypeProjector.hpp"
#include "TypeValidator.hpp"
#include "../../../value/ValueType.hpp"

namespace environment { class Environment; }

namespace vm::compiler::types
{
    /**
     * MYT-744: the type of `c ? a : b`, a type both branches have or are
     * converted to:
     *   - a primitive and its box class give the primitive, an int and a float
     *     (or one of them and the other's box) a float; a box that may be null
     *     stays a box;
     *   - null beside a class gives that class, beside a primitive its box;
     *   - two classes give the one that the other is, else their nearest common
     *     superclass, else the interface both implement if it is the only one,
     *     else Object.
     * A primitive is no Object, so `c ? 1 : "a"` has no type and is an error.
     * Shared by the compiler and the language server.
     */
    class ConditionalType
    {
    public:
        struct Branch
        {
            std::string type;  // "int", "Dog", "Box<Int>", "null"; "" when unknown
            bool mayBeNull = false;
        };

        enum class Kind { Known, Unknown, None };

        struct Result
        {
            Kind kind = Kind::Unknown;
            std::string type;        // without `?`; "null" when both branches are null
            bool mayBeNull = false;
        };

        ConditionalType(const environment::Environment& environment, const TypeValidator& validator);

        Result of(const Branch& left, const Branch& right) const;

        // int, float, bool, string: never null.
        static bool isPrimitive(const std::string& type);

    private:
        const environment::Environment& environment;
        const TypeValidator& validator;
        SupertypeProjector projector;

        std::string typeOf(const Branch& left, const Branch& right) const;
        std::string besideNull(const std::string& other) const;
        bool isKnownType(const std::string& type) const;
        std::string commonSupertype(const std::string& left, const std::string& right) const;
        // Every class and interface above `type`, nearest first, without Object.
        std::vector<std::string> supertypesOf(const std::string& type) const;
        std::vector<std::string> directSupertypes(const std::string& type) const;
        bool fits(const std::string& target, const std::string& source) const;
    };
}
