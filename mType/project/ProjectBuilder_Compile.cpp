#include "ProjectBuilder.hpp"
#include <cstddef>
#include <filesystem>
#include <iostream>
#include <utility>
#include "ParsedProject.hpp"
#include "../analysis/UnusedVariableAnalyzer.hpp"
#include "../diagnostics/DiagnosticList.hpp"
#include "../services/ScriptInterpreter.hpp"
#include "../services/ImplicitReflectionImport.hpp"
#include "../services/ImportManager.hpp"
#include "../services/BytecodeService.hpp"
#include "../services/OptimizationService.hpp"
#include "../lexer/Lexer.hpp"
#include "../parser/Parser.hpp"
#include "../vm/compiler/BytecodeCompiler.hpp"
#include "../environment/EnvironmentBuilder.hpp"
#include "ImportManagerConfig.hpp"
#include "PackageLinker.hpp"

namespace project
{
    bool ProjectBuilder::compileFile(const std::string& sourcePath,
                                      const std::string& outputPath,
                                      const ProjectConfig& config,
                                      std::vector<diagnostics::Diagnostic>& warnings)
    {
        try
        {
            services::ScriptInterpreter interpreter;
            // As compileToProgram: a source can use its packages' classes.
            const auto packages = PackageLinker::find(config);
            PackageLinker::registerSymbols(packages, interpreter.getEnvironment(), warnings);

            services::ImportConfig imports;
            imports.searchPaths = PackageLinker::searchPaths(config);
            imports.aliases = mergedAliases(config, workspaceAliases);
            imports.parsedFiles = parsedFiles;
            imports.libraryImports = PackageLinker::imports(config);
            imports.libraries = PackageLinker::references(packages);
            interpreter.compileToFile(sourcePath, outputPath, imports);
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
        parsed.packages = PackageLinker::find(config);
        PackageLinker::registerSymbols(parsed.packages, parsed.environment, parsed.warnings);

        auto importManager = std::make_unique<services::ImportManager>();
        configureImportManager(*importManager, config, workspaceAliases, workspaceAdditionalRoots);
        importManager->setLibraryImports(PackageLinker::imports(config));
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
        program.setLibraries(PackageLinker::references(parsed.packages));
        return program;
    }
}
