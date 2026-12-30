#pragma once
#include <string>
#include <cstddef>
#include <memory>
#include <functional>
#include <map>
#include <vector>
#include <unordered_map>
#include "../value/ValueType.hpp"
#include "../environment/Environment.hpp"
#include "../ast/ASTNode.hpp"
#include "../constants/ExecutionMode.hpp"
#include "../vm/bytecode/BytecodeProgram.hpp"
#include "../vm/runtime/LibraryLoader.hpp"
#include "../project/mtclib/TransitiveDependencyLoader.hpp"
#include "../diagnostics/Diagnostic.hpp"
#include "CompiledFile.hpp"

#include "../environment/registry/NativeRegistry.hpp"

// Forward declarations
namespace vm::compiler
{
    class BytecodeCompiler;
}

namespace vm::runtime
{
    class VirtualMachine;
}

namespace services
{
    class OptimizationService;
    class NativeFunctionRegistry;
    class ImportResolver;
    class ParsedFiles;
    class BytecodeService;
    struct ImportConfig;
    struct LibraryImports;
    class ScriptAPI;
    class ExecutionStrategy;
}

namespace project
{
    struct ProjectConfig;
}

namespace services
{
    using NativeFunction = environment::registry::NativeFunction;

    class ScriptInterpreter
    {
    private:
        std::shared_ptr<environment::Environment> environment;
        std::unique_ptr<vm::compiler::BytecodeCompiler> compiler;
        std::shared_ptr<vm::runtime::VirtualMachine> vm;  // Changed to shared_ptr for enable_shared_from_this support
        std::unique_ptr<OptimizationService> optimizationService;
        std::unique_ptr<NativeFunctionRegistry> nativeRegistry;
        std::unique_ptr<ImportResolver> importResolver;
        std::unique_ptr<BytecodeService> bytecodeService;
        std::unique_ptr<ScriptAPI> scriptAPI;
        std::unique_ptr<ExecutionStrategy> executionStrategy;
        std::unique_ptr<vm::bytecode::BytecodeProgram> cachedBytecodeProgram;  // Keep compiled program alive for C++ API calls
        // MYT-719: loadFromProgram(p, false) registered the program; its
        // definitions are completed once its libraries are loaded.
        bool definitionsPending = false;
        std::unique_ptr<vm::runtime::LibraryLoader> libraryLoader;  // Library loading support
        std::shared_ptr<project::mtclib::TransitiveDependencyLoader> transitiveDependencyLoader;

        // Execution mode
        constants::ExecutionMode executionMode;

        // Script parsing and setup helpers
        std::pair<std::unique_ptr<ast::ASTNode>, std::unique_ptr<ImportManager>> parseScriptFile(const std::string& filename);
        value::Value executeScriptAST(std::unique_ptr<ast::ASTNode> ast);

        // Constructor helper
        void initializeServices();
        void createCompiler();

        // MYT-310 — cached so parseScriptFile() can configure the
        // per-script ImportManager with the same search paths / aliases
        // that --build / --compile already wire in.
        std::vector<std::string> pendingSearchPaths_;
        std::unordered_map<std::string, std::string> pendingAliases_;
        std::string pendingProjectRoot_;

        // MYT-757 (ScriptInterpreter_Packages.cpp): the project that
        // tryLoadAmbientProject found, and why a package of it cannot be used.
        std::unique_ptr<project::ProjectConfig> ambientProject;
        std::map<std::string, std::string> packageProblems;

        using Libraries = std::vector<project::mtclib::MtcLibProgram>;
        // The compiled packages of the ambient project that can be used.
        Libraries findPackages();
        // What the program in the file was compiled with: beside the file, in
        // the project above it, and where libraries are installed.
        Libraries librariesOf(const vm::bytecode::BytecodeProgram& program, const std::string& file);
        // The same places for a library that the program loads as it runs.
        void lookForLibrariesOf(const std::string& programFile);
        // What an `import lib` in the script may name.
        LibraryImports libraryImports() const;
        // Compiles the script as a build of the project does, against an
        // environment of its own: what runs is the compiled program.
        vm::bytecode::BytecodeProgram compileWithPackages(const std::string& filename, const Libraries& packages);
        void runWithLibraries(vm::bytecode::BytecodeProgram program, Libraries libraries);
        void loadWithLibraries(vm::bytecode::BytecodeProgram program, Libraries libraries);
        void loadLibraries(Libraries libraries);

        void runCachedStaticInitializers();

    public:
        ScriptInterpreter();
        explicit ScriptInterpreter(constants::ExecutionMode mode);
        ~ScriptInterpreter();
        void runScript(const std::string& filename);

        // MYT-310 — apply alias / search-path / project-root configuration
        // discovered from an ambient .mtproj so that `mType.exe script.mt`
        // resolves `@pkg/...` imports identically to `mType.exe --build`.
        void applyImportConfig(const std::vector<std::string>& searchPaths,
                                const std::unordered_map<std::string, std::string>& aliases,
                                const std::string& projectRoot);

        // MYT-310 — walk upward from the script's directory looking for an
        // ambient .mtproj; if found, merge workspace + mt_modules + <Alias>
        // entries (project::mergedAliases) and call
        // applyImportConfig. Returns true when a project was found and
        // applied. Failures are swallowed (logged to stderr) so a broken
        // .mtproj does not block scripts that don't depend on its aliases.
        bool tryLoadAmbientProject(const std::string& scriptPath);
        void parseAndRegisterClasses(const std::string& filename);

        // Bytecode compilation and execution. The first form also resolves
        // imports through the project tryLoadAmbientProject() found, if any.
        CompiledFile compileToFile(const std::string& sourceFile, const std::string& outputFile);
        CompiledFile compileToFile(const std::string& sourceFile, const std::string& outputFile,
                                   const ImportConfig& config);
        void runCompiledBytecode(const std::string& bytecodeFile);
        void loadCompiledBytecode(const std::string& bytecodeFile);  // Load without executing
        void loadFromProgram(vm::bytecode::BytecodeProgram program,
                             bool runStaticInitializers = true);  // Load from in-memory program; false: libraries
                                                                  // follow, then runStaticInitializersForLoadedPrograms()
        void runFromProgram(vm::bytecode::BytecodeProgram program);   // Load and execute in-memory program
        void loadLibrary(const std::string& mtcLibPath);             // Load a .mtcLib library
        void loadLibraryWithDependencies(const std::string& mtcLibPath);  // Load with transitive deps
        void unloadLibrary(const std::string& libraryName);              // Unload a loaded library
        void loadLibrariesWithDependencies(const std::vector<std::string>& paths);  // Batch load with transitive deps
        void addLibrarySearchPath(const std::string& path);              // Add search path for dep resolution
        // MYT-757: loads the libraries that the program loadFromProgram(p, false)
        // took was compiled with; `programFile` is the file it came from.
        void loadLibrariesOfProgram(const std::string& programFile);
        void runStaticInitializersForLoadedPrograms();

        // Execution mode control
        void setExecutionMode(constants::ExecutionMode mode);
        constants::ExecutionMode getExecutionMode() const;

        // Memory management methods
        void resetForRebuild();
        void cleanupRegistries();
        size_t cleanupUnusedInterfaces();
        std::vector<std::string> findUnusedInterfaces() const;
        
        // Native function registration
        void registerNativeFunction(const std::string& name, NativeFunction function);
        void registerNativeVariable(const std::string& name, const value::Value& value);

        // Native class support
        void registerNativeClass(const std::string& name);
        void registerNativeMethod(const std::string& className,
                                  const std::string& methodName,
                                  NativeFunction function,
                                  bool isStatic = false);
        void registerNativeField(const std::string& className,
                                 const std::string& fieldName,
                                 const value::Value& value,
                                 bool isStatic = false);

        // C++ to mType calling interface
        // Function calling
        value::Value callFunction(const std::string& functionName, const std::vector<value::Value>& args = {});

        // Method calling on objects
        value::Value callMethod(const value::Value& object, const std::string& methodName,
                                const std::vector<value::Value>& args = {});

        // Static method calling
        value::Value callStaticMethod(const std::string& className, const std::string& methodName,
                                      const std::vector<value::Value>& args = {});

        // Lambda invocation from C++
        value::Value callLambda(const value::Value& lambda,
                                const std::vector<value::Value>& args = {});

        // Static field access
        value::Value getStaticField(const std::string& className, const std::string& fieldName);
        void setStaticField(const std::string& className, const std::string& fieldName, const value::Value& value);

        // Variable access
        value::Value getVariable(const std::string& variableName);
        void setVariable(const std::string& variableName, const value::Value& value);

        // Object creation and manipulation
        value::Value createObject(const std::string& className, const std::vector<value::Value>& constructorArgs = {});

        // Utility methods for native functions working with objects
        bool isObjectOfClass(const value::Value& object, const std::string& className);
        std::string getObjectClassName(const value::Value& object);

        // Interface checking - returns true if the class implements the specified interface
        bool classImplementsInterface(const std::string& className, const std::string& interfaceName);


        // Access to environment and VM for advanced operations
        std::shared_ptr<environment::Environment> getEnvironment() const;
        std::shared_ptr<vm::runtime::VirtualMachine> getVM() const { return vm; }

        // MYT-35 follow-up — non-fatal warnings collected during the most
        // recent compile (e.g., MYT-49 unused variables, MYT-50 missing
        // @Override). Drained by the CLI driver after runScript() returns.
        // Returns an empty vector if the compiler has not been built yet.
        const std::vector<diagnostics::Diagnostic>& getCompilerWarnings() const;

        // Debug support
        void enableDebugging();
        void disableDebugging();

        // Internal API for updating bytecode program reference (used by BytecodeService)
        void setCurrentBytecodeProgram(const vm::bytecode::BytecodeProgram* program);
    };
}
