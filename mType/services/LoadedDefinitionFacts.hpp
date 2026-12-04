#pragma once
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>
#include "../ast/AccessModifier.hpp"
#include "../vm/bytecode/BytecodeProgram.hpp"

namespace runtimeTypes::klass
{
    class ClassDefinition;
    class FieldDefinition;
    class MethodDefinition;
}

namespace services
{
    /**
     * MYT-611: the facts of class metadata (.mtc / .mtcLib format v16) that a
     * loaded definition used to lose, applied the same way by both loaders:
     * BytecodeService (a program run from bytecode) and LibrarySymbolProvider
     * (the stubs a library's consumer compiles against).
     *
     *  - the declared `?` of a field and of a method's return type, so a
     *    consumer gets the null-safety errors the source would give;
     *  - a constructor's access modifier (every loaded one was public);
     *  - trivial (copy-only) constructors, so `new` keeps its fast path.
     */
    class LoadedDefinitionFacts
    {
    public:
        using Program = vm::bytecode::BytecodeProgram;
        using ClassMap = std::unordered_map<std::string, std::shared_ptr<runtimeTypes::klass::ClassDefinition>>;

        static void applyField(runtimeTypes::klass::FieldDefinition& field, const Program::FieldMetadata& metadata);
        static void applyMethod(runtimeTypes::klass::MethodDefinition& method,
                                const Program::MethodMetadata& metadata);
        static ast::AccessModifier constructorAccess(const Program::ConstructorMetadata& metadata);

        // Call once every class of `classes` is populated and linked to its
        // parent. Constructors are matched by position (both sides are in
        // declaration order). The copies are stored by field name and get
        // their field indices here; a constructor stays ordinary when a field
        // is missing or the parent's default constructor does more than
        // nothing (TrivialConstructorMarker's rule, checked against the
        // classes actually loaded).
        static void restoreTrivialConstructors(const std::vector<Program::ClassMetadata>& classes,
                                               const ClassMap& classMap);
    };
}
