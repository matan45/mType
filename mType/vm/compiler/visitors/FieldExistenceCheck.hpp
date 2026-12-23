#pragma once
#include <string>
#include "CompilerContext.hpp"
#include "../../../ast/NodeClassesDeclaration.hpp"
#include "../../../environment/registry/ClassDefinition.hpp"
#include "../../../errors/SourceLocation.hpp"

namespace vm::compiler::visitors
{
    /**
     * Refuses the name of a field that the receiver's static type does not
     * have, as an unknown method is refused. It compiled, and failed when it
     * ran, or read null (`array[i].nope`).
     *
     * A receiver whose type the compiler does not know is left to run time.
     */
    class FieldExistenceCheck
    {
    public:
        explicit FieldExistenceCheck(CompilerContext& context);

        // `receiver.field`. An object also reads the static fields of its class.
        void instanceField(ast::ASTNode* receiver, const std::string& field, const errors::SourceLocation& location) const;

        // `super.field` in the class being compiled.
        void superField(const std::string& field, const errors::SourceLocation& location) const;

        // `Class::field`, with the class as written.
        void staticField(const std::string& qualifiedName, const errors::SourceLocation& location) const;

    private:
        using ClassPtr = std::shared_ptr<runtimeTypes::klass::ClassDefinition>;

        CompilerContext& ctx;

        // "" for a primitive, and when it is not known.
        std::string receiverClassName(ast::ASTNode* receiver) const;
        // A type parameter has the fields of its bounds.
        void typeParameterField(const std::string& typeParameter, const std::string& field,
                                const errors::SourceLocation& location) const;
        static void requireField(const ClassPtr& classDef, const std::string& field,
                                 const errors::SourceLocation& location);
    };
}
