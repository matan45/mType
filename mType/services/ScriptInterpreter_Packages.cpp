#include "ScriptInterpreter.hpp"
#include <exception>
#include <filesystem>
#include <iostream>
#include <optional>
#include <string>
#include <utility>
#include <vector>
#include "BytecodeService.hpp"
#include "ImplicitReflectionImport.hpp"
#include "ImportManager.hpp"
#include "ImportResolver.hpp"
#include "OptimizationService.hpp"
#include "../analysis/UnusedVariableAnalyzer.hpp"
#include "../diagnostics/DiagnosticList.hpp"
#include "../environment/EnvironmentBuilder.hpp"
#include "../optimizer/passes/annotation_folding/AnnotationConstantResolver.hpp"
#include "../project/PackageLinker.hpp"
#include "../project/ProjectConfigParser.hpp"
#include "../project/mtclib/ProgramLibraries.hpp"
#include "../vm/compiler/BytecodeCompiler.hpp"

// MYT-757: the libraries a script or a compiled program is run with.
namespace services
{
    namespace
    {
        using project::mtclib::MtcPathResolver;
        using project::mtclib::ProgramLibraries;

        // Never the current folder: a program is run from anywhere.
        std::string libsBeside(const std::string& programFile)
        {
            return (std::filesystem::absolute(programFile).parent_path() / "libs").string();
        }

        // Beside the program, and where a build of the project above it looks.
        std::vector<std::string> foldersOf(const std::string& programFile)
        {
            std::vector<std::string> folders{libsBeside(programFile)};
            try
            {
                project::ProjectConfigParser parser;
                const auto file = parser.findProject(std::filesystem::absolute(programFile).parent_path().string());
                if (!file) return folders;
                const auto config = parser.parse(*file);
                std::string ofProject = (std::filesystem::path(config->projectRoot) / "libs").string();
                if (ofProject != folders.front()) folders.push_back(std::move(ofProject));
                for (auto& path : project::PackageLinker::searchPaths(*config)) folders.push_back(std::move(path));
            }
            catch (const std::exception&)
            {
                // A compiled program does not need a project: the error for a
                // library that is missing lists the places that count.
            }
            return folders;
        }

        // `places`: where libraries are installed.
        std::vector<project::mtclib::MtcLibProgram> findNamed(const vm::bytecode::BytecodeProgram& program,
                                                              const std::vector<std::string>& folders, MtcPathResolver places)
        {
            places.addFirstSearchPaths(folders);
            std::vector<std::string> notes;
            auto libraries = ProgramLibraries::find(program.getLibraries(), places, notes);
            for (const auto& note : notes) std::cerr << "[mType] Warning: " << note << "\n";
            return libraries;
        }

        // Natives a host added are known to its interpreter only.
        void addHostNatives(const environment::Environment& from, environment::Environment& to)
        {
            const auto natives = from.getNativeRegistry();
            const auto known = to.getNativeRegistry();
            for (const auto& name : natives->getAllNativeFunctionNames())
            {
                if (!known->hasNativeFunction(name)) known->registerNativeFunction(name, natives->findNativeFunction(name));
            }
        }
    }

    ScriptInterpreter::Libraries ScriptInterpreter::findPackages()
    {
        packagesProblem.clear();
        if (!ambientProject) return {};
        try
        {
            return project::PackageLinker::find(*ambientProject);
        }
        catch (const std::exception& e)
        {
            // As a broken .mtproj: no error for a script that uses no package.
            // An `import lib` gives the whole text, with the places.
            packagesProblem = e.what();
            std::cerr << "[mType] Warning: going on without the packages of project '" << ambientProject->name
                      << "': " << packagesProblem.substr(0, packagesProblem.find('\n')) << "\n";
            return {};
        }
    }

    LibraryImports ScriptInterpreter::libraryImports() const
    {
        return project::PackageLinker::imports(*ambientProject, packagesProblem);
    }

    ScriptInterpreter::Libraries ScriptInterpreter::librariesOf(const vm::bytecode::BytecodeProgram& program,
                                                                const std::string& file)
    {
        lookForLibrariesOf(file);
        if (program.getLibraries().empty()) return {};
        return findNamed(program, foldersOf(file), transitiveDependencyLoader->getPathResolver());
    }

    void ScriptInterpreter::lookForLibrariesOf(const std::string& programFile)
    {
        transitiveDependencyLoader->setProgramFolders(
            [file = std::filesystem::absolute(programFile).string()] { return foldersOf(file); });
    }

    vm::bytecode::BytecodeProgram ScriptInterpreter::compileWithPackages(const std::string& filename,
                                                                         const Libraries& packages)
    {
        const auto compileEnvironment = environment::EnvironmentBuilder().build();
        addHostNatives(*environment, *compileEnvironment);
        std::vector<diagnostics::Diagnostic> warnings;
        project::PackageLinker::registerSymbols(packages, compileEnvironment, warnings);

        auto [ast, importManager] = parseScriptFile(filename);
        compileEnvironment->setImportManager(importManager.get());
        ImportResolver(compileEnvironment).resolveImports(ast.get());
        ImplicitReflectionImport::apply(ast.get(), *importManager, *compileEnvironment);
        diagnostics::addNew(warnings, analysis::UnusedVariableAnalyzer::analyze(ast.get()));
        optimizer::passes::annotation_folding::AnnotationConstantResolver::resolve(ast.get());
        ast = optimizationService->applyOptimizations(std::move(ast), compileEnvironment);

        vm::compiler::BytecodeCompiler packageCompiler(compileEnvironment, true);
        auto program = packageCompiler.compile(ast.get());
        diagnostics::addNew(warnings, packageCompiler.takeWarnings());
        for (auto& warning : warnings) compiler->addWarning(std::move(warning));
        return program;
    }

    void ScriptInterpreter::loadLibraries(Libraries libraries)
    {
        transitiveDependencyLoader->loadPrograms(std::move(libraries), *vm, environment);
    }

    void ScriptInterpreter::runWithLibraries(vm::bytecode::BytecodeProgram program, Libraries libraries)
    {
        std::function<void()> load;
        if (!libraries.empty()) load = [&] { loadLibraries(std::move(libraries)); };
        cachedBytecodeProgram = bytecodeService->runFromProgram(std::move(program), load);
        definitionsPending = false;
    }

    void ScriptInterpreter::loadWithLibraries(vm::bytecode::BytecodeProgram program, Libraries libraries)
    {
        if (libraries.empty())
        {
            loadFromProgram(std::move(program), true);
            return;
        }
        loadFromProgram(std::move(program), false);
        loadLibraries(std::move(libraries));
        runStaticInitializersForLoadedPrograms();
    }

    void ScriptInterpreter::loadLibrariesOfProgram(const std::string& programFile)
    {
        // What is above an executable is not its project.
        const std::vector<std::string> folders{libsBeside(programFile)};
        transitiveDependencyLoader->setProgramFolders([folders] { return folders; });
        loadLibraries(findNamed(*cachedBytecodeProgram, folders, transitiveDependencyLoader->getPathResolver()));
    }
}
