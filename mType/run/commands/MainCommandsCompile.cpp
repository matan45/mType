#include "MainCommands.hpp"

#include "../ErrorReporting.hpp"
#include "../ScriptAnalyzer.hpp"
#include "../../services/ScriptInterpreter.hpp"
#include "../../vm/runtime/VirtualMachine.hpp"

#include <exception>
#include <iostream>
#include <string>

namespace runMain::commands
{
    std::optional<int> handleCompileCommand(int argc, char* argv[])
    {
        // --compile may appear anywhere in argv (preserves original scan).
        int compileIdx = -1;
        for (int i = 1; i < argc; ++i)
        {
            if (std::string(argv[i]) == "--compile")
            {
                compileIdx = i;
                break;
            }
        }
        if (compileIdx < 0) return std::nullopt;

        std::string sourceFile;
        for (int j = compileIdx + 1; j < argc; ++j)
        {
            std::string arg = argv[j];
            if (arg[0] != '-')
            {
                sourceFile = arg;
            }
        }

        if (sourceFile.empty())
        {
            std::cerr << "Error: No source file specified for --compile\n";
            return 1;
        }

        std::string outputFile = sourceFile + "c"; // .mt -> .mtc

        try
        {
            std::cout << "Compiling " << sourceFile << " to " << outputFile << "...\n";

            services::ScriptInterpreter interpreter(constants::ExecutionMode::BYTECODE_VM);
            // The .mtproj a direct run of the file would use (MYT-718).
            interpreter.tryLoadAmbientProject(sourceFile);
            interpreter.compileToFile(sourceFile, outputFile);
            return 0;
        }
        catch (const std::exception& e)
        {
            runMain::reportException(e);
            return 1;
        }
    }

    // `--run-cached FILE`, with JIT flags (`--no-jit`, the thresholds) before or after it
    // (MYT-592: the pair used to fall through to the source path, which lexed
    // the .mtc as a script).
    std::optional<int> handleRunCachedCommand(int argc, char* argv[])
    {
        std::string cachedFile;
        bool runCached = false;
        bool enableJit = true;
        for (int i = 1; i < argc; ++i)
        {
            const std::string arg = argv[i];
            if (arg == "--run-cached")
                runCached = true;
            else if (arg == "--no-jit")
                enableJit = false;
            else if (isJitThresholdFlag(arg))
                continue;  // applyJitThresholdFlags has read it
            else if (cachedFile.empty())
                cachedFile = arg;
            else
                return std::nullopt;
        }
        if (!runCached || cachedFile.empty())
        {
            return std::nullopt;
        }

        try
        {
            std::cout << "Loading cached bytecode from " << cachedFile << "...\n";

            services::ScriptInterpreter interpreter;
            if (enableJit)
            {
                interpreter.getVM()->setJitEnabled(true);
            }
            interpreter.runCompiledBytecode(cachedFile);
            return 0;
        }
        catch (const std::exception& e)
        {
            runMain::reportException(e);
            return 1;
        }
    }

    std::optional<int> handleTestScriptObjectsCommand(int argc, char* argv[])
    {
        if (argc < 3 || std::string(argv[1]) != "--test-script-objects")
        {
            return std::nullopt;
        }

        std::string scriptFile = argv[2];

        try
        {
            demonstrateScriptObjectUsage(scriptFile, constants::ExecutionMode::BYTECODE_VM);
            return 0;
        }
        catch (const std::exception& e)
        {
            runMain::reportException(e);
            return 1;
        }
    }

    std::optional<int> handleFindScriptClassesCommand(int argc, char* argv[])
    {
        if (argc < 3 || std::string(argv[1]) != "--find-script-classes")
        {
            return std::nullopt;
        }

        std::string scriptFile = argv[2];

        try
        {
            std::cout << "Analyzing script: " << scriptFile << "\n";
            std::cout << "(Parsing and registering classes for analysis)\n\n";

            services::ScriptInterpreter interpreter(constants::ExecutionMode::BYTECODE_VM);

            // Parse and register classes without executing the script
            interpreter.parseAndRegisterClasses(scriptFile);

            // Query and print all @Script annotated classes
            auto env = interpreter.getEnvironment();
            printScriptAnnotatedClasses(env);

            return 0;
        }
        catch (const std::exception& e)
        {
            runMain::reportException(e);
            return 1;
        }
    }
}
