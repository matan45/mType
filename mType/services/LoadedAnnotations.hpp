#pragma once
#include <memory>
#include <vector>
#include "../vm/bytecode/BytecodeProgram.hpp"

namespace ast::nodes::annotations
{
    class AnnotationNode;
}

namespace environment
{
    class Environment;
}

namespace runtimeTypes::klass
{
    class ClassDefinition;
    class ConstructorDefinition;
    class FieldDefinition;
    class InterfaceDefinition;
    class MethodDefinition;
    struct MethodSignature;
}

namespace services
{
    /**
     * MYT-548: the annotations of a loaded definition, restored the same way
     * by both loaders: BytecodeService (a program run from a .mtc) and
     * LibrarySymbolProvider (the stubs of a .mtcLib, which a consumer
     * compiles against and runs with). The .mtc path restored them (MYT-108,
     * MYT-109, MYT-110, MYT-545); a library's stubs had none, so reflection
     * on a class of a .mtcLib found no annotation at all (the reflection
     * parity suite's first finding), and its annotation declarations, with
     * their defaults and meta-annotations, were never registered.
     */
    class LoadedAnnotations
    {
    public:
        using Program = vm::bytecode::BytecodeProgram;

        static std::shared_ptr<ast::nodes::annotations::AnnotationNode> node(const Program::AnnotationData& data);

        // Registers each declaration (parameters with their defaults, the
        // meta-annotations) unless one of that name is registered already.
        static void registerDeclarations(environment::Environment& environment,
                                         const std::vector<Program::AnnotationDeclData>& declarations);

        static void applyClass(runtimeTypes::klass::ClassDefinition& classDef, const Program::ClassMetadata& metadata);
        static void applyInterface(runtimeTypes::klass::InterfaceDefinition& interfaceDef,
                                   const Program::InterfaceMetadata& metadata);
        // MYT-651 (format v20): an interface method's own annotations and its
        // parameters' (1:1: a signature has no `this` parameter). Applied
        // before the signature is added to its InterfaceDefinition.
        static void applyInterfaceMethod(runtimeTypes::klass::MethodSignature& signature,
                                         const Program::InterfaceMethodSignature& metadata);
        static void applyField(runtimeTypes::klass::FieldDefinition& field, const Program::FieldMetadata& metadata);
        // The method's own annotations and its parameters'. An instance
        // method's parameter list starts with `this`, which the metadata does
        // not record: its slot gets no annotations.
        static void applyMethod(runtimeTypes::klass::MethodDefinition& method, const Program::MethodMetadata& metadata,
                                bool isStatic);
        // The constructor's own annotations and its parameters' (1:1).
        static void applyConstructor(runtimeTypes::klass::ConstructorDefinition& constructor,
                                     const Program::ConstructorMetadata& metadata);
    };
}
