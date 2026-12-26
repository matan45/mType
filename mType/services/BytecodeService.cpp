#include "BytecodeService.hpp"
#include <cstddef>
#include <cstring>
#include <fstream>
#include <filesystem>
#include <iostream>
#include "BytecodeExecutor.hpp"
#include "ImplicitReflectionImport.hpp"
#include "ImportManager.hpp"
#include "OptimizationService.hpp"
#include "ScriptFileKind.hpp"
#include "ScriptAPI.hpp"
#include "../analysis/UnusedVariableAnalyzer.hpp"
#include "../diagnostics/DiagnosticList.hpp"
#include "../errors/FileException.hpp"
#include "../lexer/Lexer.hpp"
#include "../parser/Parser.hpp"
#include "../vm/compiler/BytecodeCompiler.hpp"
#include "../vm/runtime/VirtualMachine.hpp"
#include "../project/mtclib/MtcLibSerializer.hpp"

namespace services
{
    namespace
    {
        using vm::bytecode::BytecodeProgram;

        // What `read` gets from the file, or an error that names the file.
        BytecodeProgram readProgram(const std::string& path, BytecodeProgram (*read)(std::istream&))
        {
            std::ifstream file(path, std::ios::binary);
            if (!file) throw errors::FileException("File does not exist: " + path); // as for a script
            try
            {
                return read(file);
            }
            catch (const std::runtime_error& e)
            {
                throw errors::FileException("Could not load " + path + ": " + e.what());
            }
        }

        // The program in a .mtc, or the one a .mtcLib container has.
        BytecodeProgram readProgramOrLibrary(std::istream& in)
        {
            char magic[6] = {};
            in.read(magic, sizeof(magic));
            const bool isMtcLib = in.gcount() == static_cast<std::streamsize>(sizeof(magic)) &&
                                  std::memcmp(magic, "MTCLIB", sizeof(magic)) == 0;
            in.clear();
            in.seekg(0, std::ios::beg);
            return isMtcLib ? std::move(project::mtclib::MtcLibSerializer::deserialize(in).bytecodeProgram)
                            : BytecodeProgram::deserialize(in);
        }
    }

    BytecodeService::BytecodeService(std::shared_ptr<environment::Environment> env,
                                     OptimizationService* optService,
                                     std::shared_ptr<vm::runtime::VirtualMachine> virtualMachine,
                                     ScriptAPI* api)
        : environment(env), optimizationService(optService), vm(virtualMachine), scriptAPI(api)
    {
    }

    BytecodeService::~BytecodeService() = default;

    std::vector<diagnostics::Diagnostic> BytecodeService::compileToFile(
        const std::string& sourceFile, const std::string& outputFile, const ImportConfig& importConfig)
    {
        using namespace lexer;
        using namespace parser;
        using namespace vm::compiler;

        requireSourceFile(sourceFile);
        Lexer lexer(sourceFile);
        auto importManager = std::make_unique<ImportManager>();
        std::filesystem::path scriptPath(sourceFile);
        std::string baseDir = scriptPath.parent_path().string();
        importManager->setBaseDirectory(baseDir);

        importManager->setSearchPaths(importConfig.searchPaths);
        importManager->setPathAliases(importConfig.aliases);
        importManager->shareParsedFiles(importConfig.parsedFiles);
        importManager->setLibraryImports(importConfig.libraryImports);

        // Anchor imports in the main file to its own resolved location.
        std::string canonicalPath = std::filesystem::canonical(sourceFile).string();
        importManager->setCurrentFilePath(canonicalPath);

        ImportManager* importMgrPtr = importManager.get();

        Parser parser(lexer, std::move(importManager));
        auto ast = parser.parseProgram();

        environment->setImportManager(importMgrPtr);
        importMgrPtr->resolveAllImports(ast.get());
        ImplicitReflectionImport::apply(ast.get(), *importMgrPtr, *environment);
        auto warnings = ::analysis::UnusedVariableAnalyzer::analyze(ast.get());

        ast = optimizationService->applyOptimizations(std::move(ast), environment);

        // Skip strict validation: the AST optimizer may have removed unused methods.
        BytecodeCompiler bytecodeCompiler(environment, true);
        auto program = bytecodeCompiler.compile(ast.get());
        program.setLibraries(importConfig.libraries);

        std::ofstream outFile(outputFile, std::ios::binary);
        if (!outFile)
        {
            throw std::runtime_error("Could not open output file: " + outputFile);
        }
        program.serialize(outFile);
        outFile.close();

        std::cout << "Successfully compiled to " << outputFile << "\n";
        std::cout << "  Instructions: " << program.getInstructionCount() << "\n";
        std::cout << "  Classes: " << program.getClasses().size() << "\n";
        diagnostics::addNew(warnings, bytecodeCompiler.takeWarnings());
        return warnings;
    }

    BytecodeProgram BytecodeService::readCompiled(const std::string& bytecodeFile)
    {
        return readProgram(bytecodeFile, &BytecodeProgram::deserialize);
    }

    BytecodeProgram BytecodeService::readCompiledOrLibrary(const std::string& bytecodeFile)
    {
        return readProgram(bytecodeFile, &readProgramOrLibrary);
    }

    void BytecodeService::runFromProgram(
        vm::bytecode::BytecodeProgram program, std::unique_ptr<vm::bytecode::BytecodeProgram>& owner,
        const std::function<void()>& loadLibraries)
    {
        auto next = std::make_unique<vm::bytecode::BytecodeProgram>(std::move(program));

        // In the order of a built executable: the program is loadedPrograms[0],
        // a class both have is the program's, a parent may be a library's.
        registerDefinitions(*next);
        if (vm)
        {
            vm->setProgram(next.get());
        }
        try
        {
            if (loadLibraries) loadLibraries();
            completeDefinitions(*next, MissingParent::ACCEPT);
            if (scriptAPI)
            {
                scriptAPI->setBytecodeProgram(next.get());
            }

            // Execute the bytecode (registers functions and runs top-level code).
            if (loadLibraries && vm) vm->runStaticInitializersOfLibraries();
            BytecodeExecutor::executeProgram(vm, *next);
        }
        catch (...)
        {
            // MYT-757: the VM still points to a program that did not start.
            // The ScriptAPI must point neither to it nor to the former one,
            // which ends here.
            if (scriptAPI)
            {
                scriptAPI->setBytecodeProgram(nullptr);
            }
            owner = std::move(next);
            throw;
        }
        owner = std::move(next);
    }

    std::unique_ptr<vm::bytecode::BytecodeProgram> BytecodeService::loadFromProgram(
        vm::bytecode::BytecodeProgram program, bool librariesFollow)
    {
        auto result = std::make_unique<vm::bytecode::BytecodeProgram>(std::move(program));

        registerDefinitions(*result);
        if (!librariesFollow)
        {
            completeDefinitions(*result, MissingParent::ACCEPT);
        }

        if (vm)
        {
            vm->setProgram(result.get());
        }

        if (scriptAPI)
        {
            scriptAPI->setBytecodeProgram(result.get());
        }

        return result;
    }
}
