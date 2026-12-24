#pragma once
#include "../../../analysis/LibraryCodeDifferences.hpp"
#include "../../../ast/ASTNode.hpp"
#include "../../../ast/GenericType.hpp"
#include "../../../ast/nodes/classes/ClassNode.hpp"
#include "../../../environment/Environment.hpp"
#include "../../../environment/registry/MethodDefinition.hpp"
#include "../../bytecode/BytecodeProgram.hpp"
#include "../../../types/UnifiedType.hpp"
#include "../../../types/TypeSubstitutionService.hpp"
#include "../../../value/ParameterType.hpp"
#include "InterfaceRegistrar.hpp"
#include "ClassInheritanceValidator.hpp"
#include "TypeDeclarations.hpp"
#include <memory>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace vm::compiler::validation
{
    class CompileTimeValidator;  // Forward declaration
}

namespace vm::compiler
{
    class BytecodeCompiler;  // Forward declaration — back-pointer for the warning sink
}

namespace vm::compiler::registration
{
    /**
     * Registers classes and their metadata for bytecode compilation
     * Handles class definition creation, inheritance linking, and metadata extraction
     */
    class ClassRegistrar
    {
    public:
        ClassRegistrar(
            std::shared_ptr<environment::Environment> environment,
            bytecode::BytecodeProgram& program,
            TypeDeclarations& typeDeclarations,
            InterfaceRegistrar* interfaceRegistrar = nullptr
        );

        ~ClassRegistrar() = default;

        // Validator setup (called after construction)
        void setCompileTimeValidator(validation::CompileTimeValidator* validator) { compileTimeValidator = validator; }

        // MYT-35 follow-up — back-pointer to the owning BytecodeCompiler so
        // analyzer-style checks (e.g., MYT-50 missing-@Override) can push
        // non-fatal Diagnostics into the compiler's warning sink.
        void setBytecodeCompiler(BytecodeCompiler* compiler) { compiler_ = compiler; }

        // Drops what is kept about the nodes of the program compiled before.
        void beginProgram();

        // Warns of the classes whose code a linked library has in another
        // version (MYT-737); once all classes are registered.
        void reportLibraryCodeDifferences();

        // Main registration methods
        void registerClassesForBytecode(ast::ASTNode* node);
        void linkParentClasses(ast::ASTNode* node);
        void validateAllClassesHaveBytecode(ast::ASTNode* node);

        // MYT-594/595: checks every class's `implements` clause. Must run after
        // linkParentClasses, because inherited methods (and the type
        // substitutions stored on each `extends` link) satisfy interfaces.
        void validateInheritedContracts(ast::ASTNode* node);

        // Convenience aliases for cleaner API
        void registerClasses(ast::ASTNode* node) { registerClassesForBytecode(node); }
        void linkParents(ast::ASTNode* node) { linkParentClasses(node); }

        // Metadata extraction
        bytecode::BytecodeProgram::ClassMetadata extractClassMetadata(ast::ClassNode* classNode) const;

        // Registers the class's static methods as callable functions.
        void registerStaticMethodFunctions(const ast::ClassNode& classNode) const;

        // A static method's callable-function entries (mangled and bare).
        void registerStaticMethodFunction(const ast::MethodNode& method, const std::string& ownerClassName) const;

    private:
        std::shared_ptr<environment::Environment> environment;
        // MYT-631: instance methods of value classes found to change `this`
        // when their class was registered (ValueThisMutation); read again
        // when the class metadata is written.
        std::unordered_set<const ast::MethodNode*> methodsChangingThis;
        ::analysis::LibraryCodeDifferences libraryCodeDifferences;
        bytecode::BytecodeProgram& program;
        InterfaceRegistrar* interfaceRegistrar;
        std::unique_ptr<ClassInheritanceValidator> inheritanceValidator;
        validation::CompileTimeValidator* compileTimeValidator = nullptr;
        BytecodeCompiler* compiler_ = nullptr;  // optional warning sink (MYT-35 follow-up)

        // Helper methods
        void registerSingleClass(ast::ClassNode* classNode);
        // MYT-718: throws when the registered class of this name is a linked
        // library's, and another one than `classNode` declares. MYT-737: notes
        // it when only the code is another one.
        void compareWithLibraryClass(ast::ClassNode* classNode);
        // The program declares it too, as it records its interfaces: it has
        // the class while the library is not loaded.
        void recordLibraryClass(ast::ClassNode* classNode);
        void registerSingleClassConstructors(
            ast::ClassNode* classNode,
            std::shared_ptr<runtimeTypes::klass::ClassDefinition> classDef
        );
        void registerSingleClassMethods(
            ast::ClassNode* classNode,
            const std::string& className,
            std::shared_ptr<runtimeTypes::klass::ClassDefinition> classDef
        );
        void registerSingleClassFields(
            ast::ClassNode* classNode,
            std::shared_ptr<runtimeTypes::klass::ClassDefinition> classDef
        );
        // Resolves a method's generic parameter declaration to a runtime
        // ParameterType, dispatching on whether the name is a registered
        // class/interface, an array form, or an actual generic type parameter.
        value::ParameterType resolveMethodParameterType(
            const std::string& className,
            const ast::GenericType* genericType
        ) const;

        void linkSingleClass(ast::ClassNode* classNode);
        void validateSingleClassInheritance(ast::ClassNode* classNode);
        void checkCircularInheritance(
            const std::string& className,
            const std::string& parentClassName,
            std::shared_ptr<runtimeTypes::klass::ClassDefinition> parentDef
        ) const;

        // Validation methods
        void validateParentClassExists(
            const std::string& parentClassName,
            const ast::SourceLocation& location
        ) const;
        void validateInheritanceDepth(
            const std::string& className,
            const ast::SourceLocation& location
        ) const;
        // Each method against the inherited method it overrides. Needs every
        // ancestor linked (MYT-732).
        void validateMethodOverrides(
            const std::shared_ptr<runtimeTypes::klass::ClassDefinition>& childClass) const;

        // Generic type substitution
        void parseAndStoreTypeSubstitutions(
            std::shared_ptr<runtimeTypes::klass::ClassDefinition> childClass,
            const std::string& parentClassNameWithGenerics,
            std::shared_ptr<runtimeTypes::klass::ClassDefinition> parentClass
        ) const;
        std::vector<std::string> parseGenericTypeArguments(const std::string& classNameWithGenerics) const;

        // NEW: UnifiedType-based substitution methods
        void parseAndStoreUnifiedTypeSubstitutions(
            std::shared_ptr<runtimeTypes::klass::ClassDefinition> childClass,
            const std::string& parentClassNameWithGenerics,
            std::shared_ptr<runtimeTypes::klass::ClassDefinition> parentClass
        ) const;

        // Type substitution service (shared across compiler)
        std::shared_ptr<::types::TypeSubstitutionService> typeSubstitutionService;

        // Shared with InterfaceRegistrar. Built-in and library classes have
        // no entry: registerSingleClass skips those that are registered.
        TypeDeclarations& typeDeclarations;

        // Classes and interfaces whose inherited methods were already checked. Imported files
        // are linked a second time when their ImportNode is visited, so the
        // post-link check must not run twice for the same declaration.
        std::unordered_set<const ast::ASTNode*> inheritanceValidated;
    };
}
