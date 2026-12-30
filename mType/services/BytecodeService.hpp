#pragma once
#include <functional>
#include <string>
#include <memory>
#include <vector>
#include <unordered_map>
#include "../diagnostics/Diagnostic.hpp"
#include "../environment/Environment.hpp"
#include "../vm/bytecode/BytecodeProgram.hpp"
#include "../vm/bytecode/LibraryReference.hpp"
#include "CompiledFile.hpp"
#include "ImportManager.hpp"
#include "PendingAnnotationChecks.hpp"

namespace vm::runtime
{
    class VirtualMachine;
}

namespace services
{
    class OptimizationService;
    class ParsedFiles;
    class ScriptAPI;

    struct ImportConfig
    {
        std::vector<std::string> searchPaths;
        std::unordered_map<std::string, std::string> aliases;
        std::shared_ptr<ParsedFiles> parsedFiles;  // of a build; else null
        LibraryImports libraryImports;
        // The packages whose types the environment has: named in the program.
        std::vector<vm::bytecode::LibraryReference> libraries;
    };

    /**
     * Service for bytecode compilation and execution
     * Handles compiling mType source to bytecode and loading/executing bytecode files
     */
    class BytecodeService
    {
    private:
        std::shared_ptr<environment::Environment> environment;
        OptimizationService* optimizationService;
        std::shared_ptr<vm::runtime::VirtualMachine> vm;
        ScriptAPI* scriptAPI;  // For updating bytecode program reference
        std::shared_ptr<PendingAnnotationChecks> pendingAnnotationChecks =
            std::make_shared<PendingAnnotationChecks>();  // MYT-719

        // Register classes from bytecode metadata into environment
        void registerClassesFromMetadata(const vm::bytecode::BytecodeProgram& program);

        // Register interfaces from bytecode metadata into environment
        void registerInterfacesFromMetadata(const std::vector<vm::bytecode::BytecodeProgram::InterfaceMetadata>& interfaces);


        // Register annotation type declarations from bytecode metadata
        // (MYT-108; MYT-548: LoadedAnnotations, shared with library loading)
        void registerAnnotationsFromMetadata(
            const std::vector<vm::bytecode::BytecodeProgram::AnnotationDeclData>& declarations);

        // MYT-719: creates and links the program's definitions, annotations
        // and interfaces first. What needs every definition (a class of this
        // program declared later, a library's) is completeDefinitions'.
        void registerDefinitions(const vm::bytecode::BytecodeProgram& program);

        // MYT-718: a type of this program may share its name with a library's
        // only when both are the same declaration.
        void requireNoOtherLibraryType(const vm::bytecode::BytecodeProgram& program) const;

        // Helper functions for class registration
        void createClassDefinitionsFirstPass(
            const vm::bytecode::BytecodeProgram& program,
            std::unordered_map<std::string, std::shared_ptr<runtimeTypes::klass::ClassDefinition>>& classMap);

        void populateClassFromMetadata(
            const vm::bytecode::BytecodeProgram::ClassMetadata& classMeta,
            std::shared_ptr<runtimeTypes::klass::ClassDefinition> classDef,
            const std::unordered_map<std::string, std::shared_ptr<runtimeTypes::klass::ClassDefinition>>& classMap);

        void addFieldsToClass(
            const std::vector<vm::bytecode::BytecodeProgram::FieldMetadata>& fields,
            std::shared_ptr<runtimeTypes::klass::ClassDefinition> classDef,
            bool isStatic);

        void addMethodsToClass(
            const std::vector<vm::bytecode::BytecodeProgram::MethodMetadata>& methods,
            std::shared_ptr<runtimeTypes::klass::ClassDefinition> classDef,
            bool isStatic);

        void addConstructorsToClass(
            const std::vector<vm::bytecode::BytecodeProgram::ConstructorMetadata>& constructors,
            std::shared_ptr<runtimeTypes::klass::ClassDefinition> classDef);

    public:
        BytecodeService(std::shared_ptr<environment::Environment> env,
                       OptimizationService* optService,
                       std::shared_ptr<vm::runtime::VirtualMachine> virtualMachine,
                       ScriptAPI* api = nullptr);
        ~BytecodeService();

        // Compile a source file to a bytecode file; `warnings` gets those of
        // the compiler, as a run of the source gives them.
        CompiledFile compileToFile(const std::string& sourceFile, const std::string& outputFile,
                                   const ImportConfig& importConfig, std::vector<diagnostics::Diagnostic>& warnings);

        // The program in a .mtc; readCompiledOrLibrary also takes that of a .mtcLib.
        static vm::bytecode::BytecodeProgram readCompiled(const std::string& bytecodeFile);
        static vm::bytecode::BytecodeProgram readCompiledOrLibrary(const std::string& bytecodeFile);

        // Load an already-deserialized bytecode program and register classes without executing
        // MYT-719: with `librariesFollow` the caller loads the program's libraries
        // next, then calls completeDefinitions.
        std::unique_ptr<vm::bytecode::BytecodeProgram> loadFromProgram(vm::bytecode::BytecodeProgram program,
                                                                       bool librariesFollow = false);

        // MYT-719: a parent no loaded program defines. ACCEPT: the script may
        // still load the library itself (loadLibrary); the annotation checks
        // that need it wait (getPendingAnnotationChecks).
        enum class MissingParent { ACCEPT, REJECT };

        // MYT-719: the second half of loading, once every definition the
        // program's classes refer to is registered: restores the trivial
        // constructors and checks the annotations (@Override, @Throw,
        // annotation types), as both need the parents and libraries.
        void completeDefinitions(const vm::bytecode::BytecodeProgram& program, MissingParent missingParent);

        // To recheck after each library load.
        const std::shared_ptr<PendingAnnotationChecks>& getPendingAnnotationChecks() const
        {
            return pendingAnnotationChecks;
        }

        // Load and execute an already-deserialized bytecode program. `owner`
        // takes it when the run is over, also a failed one, and keeps it alive:
        // the VM and the ScriptAPI call into it afterwards. `loadLibraries`
        // loads what the program was compiled with, once its own definitions
        // are registered.
        void runFromProgram(vm::bytecode::BytecodeProgram program,
                            std::unique_ptr<vm::bytecode::BytecodeProgram>& owner,
                            const std::function<void()>& loadLibraries = {});
    };
}
