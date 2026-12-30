#pragma once
#include "ProjectConfig.hpp"
#include <cstddef>
#include "../diagnostics/Diagnostic.hpp"
#include "../vm/bytecode/BytecodeProgram.hpp"
#include <functional>
#include <chrono>
#include <vector>
#include <memory>
#include <optional>
#include <string>
#include <unordered_map>
#include "../services/CompiledFile.hpp"

namespace environment
{
    class Environment;
}

namespace services
{
    class ScriptInterpreter;
    class ImportManager;
    class ParsedFiles;
}

namespace project
{
    struct ParsedProject;

    // A source file that build() has compiled.
    struct BuiltFile
    {
        std::string source;
        std::string output;  // empty: the files that import this one have it
        services::CompiledFile compiled;
    };

    struct BuildResult
    {
        bool success = true;
        size_t filesCompiled = 0;
        std::vector<BuiltFile> files;
        size_t filesFailed = 0;
        std::vector<std::string> errors;
        std::vector<diagnostics::Diagnostic> warnings;  // each one once
        std::chrono::milliseconds duration{0};
    };

    struct BuildProgress
    {
        size_t current;
        size_t total;
        std::string currentFile;
    };

    using ProgressCallback = std::function<void(const BuildProgress&)>;

    class ProjectBuilder
    {
    public:
        ProjectBuilder();
        ~ProjectBuilder();

        void setProgressCallback(ProgressCallback callback);

        // Set workspace context for cross-project imports.
        // aliases: map of @projectName -> absolute project root path
        // additionalRoots: allowed roots for security containment
        void setWorkspaceContext(
            const std::unordered_map<std::string, std::string>& aliases,
            const std::vector<std::string>& additionalRoots);

        BuildResult build(const ProjectConfig& config);

        BuildResult buildLibrary(const ProjectConfig& config, const std::string& outputPath);

        // Build library using a pre-configured environment (with native functions registered)
        BuildResult buildLibrary(const ProjectConfig& config, const std::string& outputPath,
                                 std::shared_ptr<environment::Environment> env);

        // Build a standalone executable with embedded bytecode
        BuildResult buildExecutable(const ProjectConfig& config, const std::string& outputPath,
                                    const std::string& launcherPath);

        void clean(const ProjectConfig& config);

        // Shared compilation pipeline: virtual source -> parse -> optimize -> bytecode,
        // as buildLibrary and buildExecutable compile the project.
        // The returned program is ready for serialization or direct execution
        // (MYT-636: tests run a .mtcLib consumer in-process with it, as the
        // exe launcher runs its embedded program).
        vm::bytecode::BytecodeProgram compileToProgram(
            const ProjectConfig& config,
            std::shared_ptr<environment::Environment> environment = nullptr);

    private:
        ProgressCallback progressCallback;
        std::unordered_map<std::string, std::string> workspaceAliases;
        std::vector<std::string> workspaceAdditionalRoots;
        std::shared_ptr<services::ParsedFiles> parsedFiles;  // while build() runs

        // The two halves of compileToProgram. `warnings` of the parsed project
        // has those of both.
        ParsedProject parse(const ProjectConfig& config, std::shared_ptr<environment::Environment> environment);
        static vm::bytecode::BytecodeProgram compile(ParsedProject& parsed);

        // One source file of build(): compiles it and counts it in `result`.
        void buildFile(const std::string& sourceFile, const ProjectConfig& config, BuildResult& result);
        // Keeps the .mtc of the files a run starts with (EntryFiles).
        void removeRepeated(const ProjectConfig& config, BuildResult& result);
        // Nothing when the file has an error, which is printed.
        std::optional<services::CompiledFile> compileFile(const std::string& sourcePath,
                                                          const std::string& outputPath,
                                                          const ProjectConfig& config,
                                                          std::vector<diagnostics::Diagnostic>& warnings);

        void ensureOutputDirectories(const ProjectConfig& config,
                                     const std::vector<std::string>& sourceFiles);

        std::string getOutputPath(const std::string& sourcePath,
                                  const ProjectConfig& config);

        void reportProgress(size_t current, size_t total, const std::string& file);
    };
}
