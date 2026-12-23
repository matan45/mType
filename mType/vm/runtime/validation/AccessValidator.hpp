#pragma once
#include "../../../ast/AccessModifier.hpp"
#include "../../../errors/AccessViolationException.hpp"
#include "../../../environment/registry/FieldDefinition.hpp"
#include "../../../environment/registry/MethodDefinition.hpp"
#include "../../../environment/registry/ConstructorDefinition.hpp"
#include "../../../environment/registry/ClassDefinition.hpp"
#include <cstddef>
#include <string>
#include <memory>

namespace vm::bytecode { class BytecodeProgram; }

namespace vm::runtime::validation
{
    /**
     * Context information for access validation
     * Contains information about the calling context and target
     */
    struct AccessContext
    {
        std::string callingClassName;    // Class making the access (empty for global scope)
        std::string targetClassName;     // Class being accessed
        bool isSameClass;                // Is calling class same as target class?
        bool isSubclass;                 // Is calling class a subclass of target class?
        bool isSetterAccess;             // Is this a setter access (for final field validation)?
        ast::SourceLocation location;    // Set by the compiler; empty for a run-time check
        // The instruction that makes the access. Its location is looked up only
        // for an error: every non-public access builds a context.
        const bytecode::BytecodeProgram* program = nullptr;
        size_t instruction = 0;

        AccessContext(
            const std::string& caller,
            const std::string& target,
            bool sameClass,
            bool subclass,
            bool setter = false,
            const ast::SourceLocation& loc = ast::SourceLocation()
        )
            : callingClassName(caller)
            , targetClassName(target)
            , isSameClass(sameClass)
            , isSubclass(subclass)
            , isSetterAccess(setter)
            , location(loc)
        {
        }

        AccessContext(
            const std::string& caller,
            const std::string& target,
            bool sameClass,
            bool subclass,
            bool setter,
            const bytecode::BytecodeProgram* accessProgram,
            size_t accessInstruction
        )
            : callingClassName(caller)
            , targetClassName(target)
            , isSameClass(sameClass)
            , isSubclass(subclass)
            , isSetterAccess(setter)
            , program(accessProgram)
            , instruction(accessInstruction)
        {
        }

        ast::SourceLocation errorLocation() const;
    };

    /**
     * Validates access control (public/private/protected) for class members
     * Used by VM runtime to enforce access modifiers at execution time
     */
    class AccessValidator
    {
    public:
        /**
         * Validates field access based on access modifier and context
         * @throws AccessViolationException if access is not allowed
         */
        static void validateFieldAccess(
            const std::string& fieldName,
            ast::AccessModifier accessModifier,
            const AccessContext& context
        );

        /**
         * Validates method access based on access modifier and context
         * @throws AccessViolationException if access is not allowed
         */
        static void validateMethodAccess(
            const std::string& methodName,
            ast::AccessModifier accessModifier,
            const AccessContext& context
        );

        /**
         * Validates constructor access based on access modifier and context
         * @throws AccessViolationException if access is not allowed
         */
        static void validateConstructorAccess(
            const std::string& className,
            ast::AccessModifier accessModifier,
            const AccessContext& context
        );

        /**
         * Checks if access is allowed based on modifier and context
         * @return true if access is allowed, false otherwise
         */
        static bool canAccess(
            ast::AccessModifier accessModifier,
            const AccessContext& context
        );

    private:
        /**
         * Internal method to determine if access is allowed
         * Implements the access control logic (PUBLIC/PRIVATE/PROTECTED)
         */
        static bool isAccessAllowed(
            ast::AccessModifier modifier,
            const AccessContext& context
        );
    };
}
