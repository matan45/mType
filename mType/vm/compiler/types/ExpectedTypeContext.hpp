#pragma once
#include "../../../value/ValueType.hpp"
#include <string>
#include <vector>

namespace vm::compiler::types
{
    /**
     * What a call expects of an argument, in the words of the caller. It is open
     * when it names a type parameter of the callee that the call does not bind.
     */
    struct ExpectedParameter
    {
        std::string type;
        bool isOpen = false;
        bool takesNull = false;  // also when `type` has no `?`
    };

    /**
     * Represents expected type information that can be propagated
     * during expression compilation for bidirectional type checking.
     *
     * This enables type inference from assignment context, allowing
     * inference of generic type parameters that appear only in return types.
     *
     * Example:
     *   Box<Int> x = createBox();  // Expected type: Box<Int>
     *                              // Propagates context to infer T=Int
     */
    struct ExpectedTypeContext
    {
        // The expected ValueType (INT, FLOAT, OBJECT, etc.)
        value::ValueType expectedType;

        // For OBJECT types, the expected class name (including generics)
        // Examples: "Box<Int>", "List<String>", "Pair<Int,String>"
        std::string expectedClassName;

        // Whether this context is active/valid
        bool isActive;

        // Set on an inactive context that hides the one around it.
        bool hidesOuter = false;

        // Whether the expression is awaited: the type is what its promise holds.
        bool isAwaited = false;

        // Whether null is expected, too: the type is written without its `?`.
        bool takesNull = false;

        // In the last two, the type says what a call leaves open, but a call that
        // gives another type is no error of its own. For the source of a for-each
        // it is `Iterable<X>` with the X of the loop variable: an `X[]` will do.
        enum class Place
        {
            VALUE,
            LOOP_SOURCE,
            CAST_OPERAND
        };
        Place place = Place::VALUE;

        // Default constructor - creates inactive context
        ExpectedTypeContext()
            : expectedType(value::ValueType::VOID)
            , expectedClassName("")
            , isActive(false)
        {
        }

        // Constructor with type information
        ExpectedTypeContext(value::ValueType type, const std::string& className = "")
            : expectedType(type)
            , expectedClassName(className)
            , isActive(true)
        {
        }

        // Factory method for creating inactive context
        static ExpectedTypeContext none()
        {
            return ExpectedTypeContext();
        }

        // Nothing is known here, whatever the expression around it is
        // expected to be.
        static ExpectedTypeContext unknown()
        {
            ExpectedTypeContext context;
            context.hidesOuter = true;
            return context;
        }

        // The same for a type whose type parameters are not resolved here, as
        // in an argument of a generic call: only its name says something.
        static ExpectedTypeContext openType(const std::string& className)
        {
            ExpectedTypeContext context = unknown();
            context.expectedClassName = className;
            return context;
        }

        // Factory method for creating context from type name
        static ExpectedTypeContext fromTypeName(value::ValueType type, const std::string& className)
        {
            return ExpectedTypeContext(type, className);
        }

        /**
         * Parse generic type arguments from expected class name
         * Example: "Box<Int>" -> ["Int"]
         *          "Pair<Int,String>" -> ["Int", "String"]
         *          "List<Box<Int>>" -> ["Box<Int>"]
         */
        std::vector<std::string> extractGenericArguments() const;

        /**
         * Get base type without generics
         * Example: "Box<Int>" -> "Box"
         *          "Pair<Int,String>" -> "Pair"
         *          "String" -> "String"
         */
        std::string getBaseClassName() const;

        /**
         * Check if the expected class name contains generic type arguments
         * Example: "Box<Int>" -> true
         *          "String" -> false
         */
        bool hasGenericArguments() const;
    };
}
