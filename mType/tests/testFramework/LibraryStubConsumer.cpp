#include "LibraryStubConsumer.hpp"
#include "TestTempDir.hpp"

#include <exception>
#include <filesystem>
#include <fstream>
#include <memory>
#include <stdexcept>
#include "InProcessLibraryConsumer.hpp"
#include "../../environment/Environment.hpp"
#include "../../environment/EnvironmentBuilder.hpp"
#include "../../lexer/Lexer.hpp"
#include "../../parser/Parser.hpp"
#include "../../project/mtclib/LibrarySymbolProvider.hpp"
#include "../../services/ImportManager.hpp"
#include "../../services/OptimizationService.hpp"
#include "../../services/ScriptInterpreter.hpp"
#include "../../vm/bytecode/BytecodeProgram.hpp"
#include "../../vm/compiler/BytecodeCompiler.hpp"

namespace tests::testFramework
{
    namespace fs = std::filesystem;

    vm::bytecode::BytecodeProgram compiledLibrary(const std::string& source)
    {
        if (!fs::exists(source)) throw std::runtime_error("library source not found at: " + source);
        const fs::path dir = TestTempDir::path() / ("library_stubs_" + fs::path(source).stem().string());
        const RemoveOnExit cleanup{{dir}};
        fs::create_directories(dir);
        const std::string mtcPath = (dir / "library.mtc").string();
        services::ScriptInterpreter compiler;
        compiler.compileToFile(source, mtcPath);
        std::ifstream in(mtcPath, std::ios::binary);
        if (!in.good()) throw std::runtime_error("cannot open " + mtcPath);
        auto program = vm::bytecode::BytecodeProgram::deserialize(in);
        in.close();  // before the directory is removed
        return program;
    }

    std::string compileAgainstStubs(const vm::bytecode::BytecodeProgram& libraryProgram,
                                    const std::string& consumerPath)
    {
        if (!fs::exists(consumerPath)) throw std::runtime_error("consumer not found at: " + consumerPath);
        environment::EnvironmentBuilder envBuilder;
        auto env = envBuilder.build();
        ::project::mtclib::LibrarySymbolProvider::registerLibrarySymbols(libraryProgram, env, {}, {}, "library");

        auto importManager = std::make_unique<services::ImportManager>();
        importManager->setCurrentFilePath(consumerPath);
        services::ImportManager* imports = importManager.get();
        ::lexer::Lexer lex(consumerPath);
        ::parser::Parser parser(lex, std::move(importManager));
        try
        {
            auto ast = parser.parseProgram();
            env->setImportManager(imports);
            imports->resolveAllImports(ast.get());
            services::OptimizationService optimizer;
            ast = optimizer.applyOptimizations(std::move(ast), env);
            ::vm::compiler::BytecodeCompiler compiler(env, true);
            compiler.compile(ast.get());
        }
        catch (const std::exception& e)
        {
            return e.what();
        }
        return "";
    }
}
