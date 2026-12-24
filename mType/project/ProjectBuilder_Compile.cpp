#include "ProjectBuilder.hpp"
#include <cstddef>
#include <filesystem>
#include <iostream>
#include <utility>
#include "ParsedProject.hpp"
#include "../analysis/LibraryCodeDifferences.hpp"
#include "../analysis/UnusedVariableAnalyzer.hpp"
#include "../diagnostics/DiagnosticList.hpp"
#include "../services/LoadedOrigins.hpp"
#include "../services/ScriptInterpreter.hpp"
#include "../services/ImplicitReflectionImport.hpp"
#include "../services/ImportManager.hpp"
#include "../services/OptimizationService.hpp"
#include "../lexer/Lexer.hpp"
#include "../parser/Parser.hpp"
#include "../vm/compiler/BytecodeCompiler.hpp"
#include "../environment/EnvironmentBuilder.hpp"
#include "ImportManagerConfig.hpp"
#include "mtclib/LibraryLinker.hpp"
#include "mtclib/LibrarySymbolProvider.hpp"
#include "MtModulesManager.hpp"
#include "Lockfile.hpp"

namespace project
{
    namespace
    {
        // If the project has a lockfile, prefer its pinned versions over
        // declared ranges. Without this a .mtproj saying `^0.0.1` will
        // not find a versioned build at the exact installed version.
        void applyLockfilePins(const ProjectConfig& config, mtclib::LibraryLinker& linker)
        {
            const std::filesystem::path lockPath = std::filesystem::path(config.projectRoot) / "mtproj.lock";
            if (!std::filesystem::exists(lockPath)) return;
            try
            {
                auto lockfile = packagemanager::Lockfile::loadFromFile(lockPath.string());
                std::unordered_map<std::string, std::string> pins;
                for (const auto& [name, locked] : lockfile.packages)
                {
                    pins[name] = locked.version;
                }
                linker.setLockfileVersions(pins);
            }
            catch (const std::exception& e)
            {
                // A corrupt lockfile must not block the build, but
                // swallowing the error silently leaves users debugging
                // mystery "wrong version picked" issues. Log so the
                // failure is visible while still falling back to
                // declared ranges. std::bad_alloc / I/O errors will
                // also surface here — they're rare enough that the
                // log line is the right place to learn about them.
                std::cerr << "Warning: failed to load lockfile at '"
                          << lockPath.string() << "': " << e.what()
                          << ". Falling back to declared version ranges.\n";
            }
        }

        std::vector<std::string> absoluteSearchPaths(const ProjectConfig& config)
        {
            std::vector<std::string> paths;
            for (const auto& searchPath : config.imports.searchPaths)
            {
                paths.push_back((std::filesystem::path(config.projectRoot) / searchPath).string());
            }
            return paths;
        }

        // Registers the classes of the project's precompiled packages, before
        // compilation. Returns the packages, and adds a warning for each two
        // that hold a class in different versions (MYT-737).
        //
        // mType supports two distribution models for <Package> deps:
        //   (a) Source distribution via mtpm: mtpm install populates
        //       mt_modules/@<name>/ with aliases pointing at the registry
        //       source. The user imports through `@<name>/...` and the
        //       compiler pulls source into the bundle the same way it
        //       handles local imports. No bytecode artifact is needed.
        //   (b) Pre-compiled distribution: a <name>.mtcLib file sits on a
        //       search path; LibraryLinker deserializes it and
        //       LibrarySymbolProvider registers its classes/interfaces.
        //
        // Partition the declared deps: anything with mt_modules source goes
        // through (a) and we skip it here (the alias-driven import path
        // does the work). Anything without falls through to (b). This is
        // what makes `mType.exe --build` succeed after `mtpm install`
        // without forcing a bytecode compile step — MYT-323's actual cause.
        std::vector<mtclib::MtcLibMetadata> linkPackages(
            const ProjectConfig& config, const std::shared_ptr<environment::Environment>& environment,
            const std::vector<std::string>& searchPaths, std::vector<diagnostics::Diagnostic>& warnings)
        {
            if (config.dependencies.packages.empty()) return {};

            packagemanager::MtModulesManager modulesMgr(config.projectRoot);
            std::vector<PackageDependency> binaryOnlyDeps;
            for (const auto& dep : config.dependencies.packages)
            {
                if (!modulesMgr.isInstalled(dep.name)) binaryOnlyDeps.push_back(dep);
            }
            if (binaryOnlyDeps.empty()) return {};

            ProjectConfig linkerConfig = config;
            linkerConfig.dependencies.packages = std::move(binaryOnlyDeps);

            mtclib::LibraryLinker linker(config.projectRoot);
            for (const auto& sp : searchPaths)
            {
                linker.addSearchPath(sp);
            }
            applyLockfilePins(config, linker);

            std::vector<mtclib::MtcLibMetadata> packages;
            analysis::LibraryCodeDifferences differences;
            for (const auto& lib : linker.linkDependencies(linkerConfig))
            {
                mtclib::LibrarySymbolProvider::registerLibrarySymbols(lib, environment);
                for (const auto& metadata : lib.bytecodeProgram.getClasses())
                {
                    differences.compare(*environment, metadata.name,
                        services::LoadedOrigins::ofClass(lib.metadata.name, lib.bytecodeProgram, metadata));
                }
                packages.push_back(lib.metadata);
            }
            diagnostics::addNew(warnings, differences.takeWarnings());
            return packages;
        }
    }

    bool ProjectBuilder::compileFile(const std::string& sourcePath,
                                      const std::string& outputPath,
                                      const ProjectConfig& config,
                                      std::vector<diagnostics::Diagnostic>& warnings)
    {
        try
        {
            services::ScriptInterpreter interpreter;
            const auto searchPaths = absoluteSearchPaths(config);

            // As compileToProgram: a source can use its packages' classes.
            linkPackages(config, interpreter.getEnvironment(), searchPaths, warnings);

            interpreter.compileToFile(sourcePath, outputPath, searchPaths, mergedAliases(config, workspaceAliases),
                                      parsedFiles);
            diagnostics::addNew(warnings, interpreter.getCompilerWarnings());
            return true;
        }
        catch (const std::exception& e)
        {
            std::cerr << "Error compiling " << sourcePath << ": " << e.what() << std::endl;
            return false;
        }
    }

    void ProjectBuilder::ensureOutputDirectories(const ProjectConfig& config,
                                                  const std::vector<std::string>& sourceFiles)
    {
        std::filesystem::path outputBase = std::filesystem::path(config.projectRoot) / config.output.directory;

        if (!std::filesystem::exists(outputBase))
        {
            std::filesystem::create_directories(outputBase);
        }

        for (const auto& sourceFile : sourceFiles)
        {
            std::string outputPath = getOutputPath(sourceFile, config);
            std::filesystem::path outputDir = std::filesystem::path(outputPath).parent_path();

            if (!std::filesystem::exists(outputDir))
            {
                std::filesystem::create_directories(outputDir);
            }
        }
    }

    std::string ProjectBuilder::getOutputPath(const std::string& sourcePath,
                                               const ProjectConfig& config)
    {
        std::filesystem::path source(sourcePath);
        std::filesystem::path projectRoot(config.projectRoot);
        std::filesystem::path outputBase = projectRoot / config.output.directory;

        std::filesystem::path relativePath = std::filesystem::relative(source, projectRoot);

        std::filesystem::path outputPath = outputBase / relativePath;

        std::string outputStr = outputPath.string();
        if (outputStr.size() >= 3 && outputStr.substr(outputStr.size() - 3) == ".mt")
        {
            outputStr = outputStr.substr(0, outputStr.size() - 3) + ".mtc";
        }
        else
        {
            outputStr += ".mtc";
        }

        return outputStr;
    }

    vm::bytecode::BytecodeProgram ProjectBuilder::compileToProgram(
        const ProjectConfig& config,
        std::shared_ptr<environment::Environment> environment)
    {
        ParsedProject parsed = parse(config, std::move(environment));
        return compile(parsed);
    }

    ParsedProject ProjectBuilder::parse(const ProjectConfig& config,
                                        std::shared_ptr<environment::Environment> environment)
    {
        ParsedProject parsed;
        parsed.environment = environment ? std::move(environment) : environment::EnvironmentBuilder().build();
        parsed.bundle = std::make_unique<BundleFile>(config);
        parsed.packages = linkPackages(config, parsed.environment, absoluteSearchPaths(config), parsed.warnings);

        auto importManager = std::make_unique<services::ImportManager>();
        configureImportManager(*importManager, config, workspaceAliases, workspaceAdditionalRoots);
        importManager->setCurrentFilePath(parsed.bundle->path().string());

        lexer::Lexer lex(parsed.bundle->path().string());
        parser::Parser parser(lex, std::move(importManager));
        parsed.root = parser.parseProgram();
        parsed.imports = parser.getImportManager();

        parsed.environment->setImportManager(parsed.imports.get());
        parsed.imports->resolveAllImports(parsed.root.get());
        // The linked libraries are registered by now: one may bring lib/reflect.
        services::ImplicitReflectionImport::apply(parsed.root.get(), *parsed.imports, *parsed.environment);

        // As for the script of a run: not in the files the project only imports.
        for (const auto& name : parsed.bundle->imports())
        {
            diagnostics::addNew(parsed.warnings,
                                analysis::UnusedVariableAnalyzer::analyze(parsed.imports->parseAndCacheAST(name)));
        }
        return parsed;
    }

    vm::bytecode::BytecodeProgram ProjectBuilder::compile(ParsedProject& parsed)
    {
        services::OptimizationService optimizationService;
        parsed.root = optimizationService.applyOptimizations(std::move(parsed.root), parsed.environment);

        vm::compiler::BytecodeCompiler compiler(parsed.environment, true);
        auto program = compiler.compile(parsed.root.get());
        diagnostics::addNew(parsed.warnings, compiler.takeWarnings());
        program.setSourceFilePath({});  // no name for a file that is about to be removed
        return program;
    }
}
