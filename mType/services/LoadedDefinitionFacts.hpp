#pragma once
#include <functional>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>
#include "../ast/AccessModifier.hpp"
#include "../ast/GenericTypeParameter.hpp"
#include "../value/ParameterType.hpp"
#include "../vm/bytecode/BytecodeProgram.hpp"

namespace runtimeTypes::klass
{
    class ClassDefinition;
    class ConstructorDefinition;
    class FieldDefinition;
    class MethodDefinition;
    struct MethodSignature;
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
     *  - trivial (copy-only) constructors, so `new` keeps its fast path;
     *  - MYT-612: the declared class of a field, a method's return type and
     *    its parameters (types::RecordedType), as registering the class from
     *    source gives them, so a consumer gets the same class checks.
     *  - MYT-545 (format v19): a method's async and synthetic flags, its type
     *    parameters with their bounds and its link name; a constructor's link
     *    name; a class's visibility and the bounds of its type parameters.
     */
    class LoadedDefinitionFacts
    {
    public:
        using Program = vm::bytecode::BytecodeProgram;
        using ClassMap = std::unordered_map<std::string, std::shared_ptr<runtimeTypes::klass::ClassDefinition>>;

        static void applyField(runtimeTypes::klass::FieldDefinition& field, const Program::FieldMetadata& metadata);
        // Call before the method is added to its class: a synthetic method
        // goes into a separate table at add time.
        static void applyMethod(runtimeTypes::klass::MethodDefinition& method,
                                const Program::MethodMetadata& metadata);
        static void applyConstructor(runtimeTypes::klass::ConstructorDefinition& constructor,
                                     const Program::ConstructorMetadata& metadata);
        static void applyClass(runtimeTypes::klass::ClassDefinition& classDef, const Program::ClassMetadata& metadata);
        static ast::AccessModifier constructorAccess(const Program::ConstructorMetadata& metadata);

        // MYT-545: type parameters from their recorded names and the bounds
        // recorded beside them (`bounds` may be shorter: no bounds).
        static std::vector<ast::GenericTypeParameter> typeParameters(
            const std::vector<std::string>& names, const std::vector<std::vector<std::string>>& bounds);

        // MYT-612: a loaded method's parameters, from their records, with the
        // implicit `this` of an instance method.
        using Parameters = std::vector<std::pair<std::string, value::ParameterType>>;
        static Parameters methodParameters(const Program::MethodMetadata& metadata, bool isStatic);

        // MYT-721: a loaded constructor's parameters, as ConstructorNode gives
        // them from source: `Box?` is the class Box, nullable. The record
        // ("Box?") was taken for the class name, so the signature did not
        // match the source one (nor the bytecode's name) and null was refused.
        static Parameters constructorParameters(const Program::ConstructorMetadata& metadata);

        // MYT-612: an interface method from its record. An untyped record
        // (written before MYT-612) keeps the class-of-that-name reading.
        static runtimeTypes::klass::MethodSignature interfaceMethod(const Program::InterfaceMethodSignature& metadata);

        // Call once every class of `classes` is populated and linked to its
        // parent. Constructors are matched by position (both sides are in
        // declaration order). The copies are stored by field name and get
        // their field indices here; a constructor stays ordinary when a field
        // is missing or the parent's default constructor does more than
        // nothing (TrivialConstructorMarker's rule, checked against the
        // classes actually loaded).
        static void restoreTrivialConstructors(const std::vector<Program::ClassMetadata>& classes,
                                               const ClassMap& classMap);

        // MYT-592: links `child` to its parent as the metadata records it,
        // type arguments included ("AbstractList<T>", "GBase<Int>"): the
        // parent is looked up by its base name and the parent's type
        // parameters are mapped to the recorded arguments, as
        // ClassRegistrar::linkSingleClass does from source. A lookup by the
        // full spelling found no class, so a class with a generic parent ran
        // from .mtc / .mtcLib with no parent: every inherited method was
        // "not found" (ArrayList.addAll, from AbstractCollection). MYT-548: an
        // empty `recordedParent` links Object (every class but Object itself
        // extends it), as the source registrar does.
        using ClassLookup = std::function<std::shared_ptr<runtimeTypes::klass::ClassDefinition>(const std::string&)>;
        static void linkParent(runtimeTypes::klass::ClassDefinition& child, const std::string& recordedParent,
                               const ClassLookup& findClass);
    };
}
