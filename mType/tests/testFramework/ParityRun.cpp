#include "ParityRun.hpp"
#include <algorithm>
#include <iterator>
#include <cstddef>
#include <exception>
#include <iostream>
#include <random>
#include <sstream>
#include <stdexcept>
#include <system_error>
#include <vector>
#include "../../diagnostics/DiagnosticRenderer.hpp"
#include "../../diagnostics/ExceptionConverter.hpp"
#include "../../services/ScriptInterpreter.hpp"
#include "../../vm/runtime/VirtualMachine.hpp"

namespace tests::testFramework
{
    namespace fs = std::filesystem;

    namespace
    {
        // A name of its own: two test processes (and both tiers) may run at once.
        std::string uniqueSuffix()
        {
            return std::to_string(std::random_device{}());
        }

        // Runs `body` with std::cout captured; restores it however `body` ends.
        template <class Body>
        std::string captured(Body&& body)
        {
            std::ostringstream buffer;
            std::streambuf* previous = std::cout.rdbuf(buffer.rdbuf());
            try
            {
                body();
            }
            catch (...)
            {
                std::cout.rdbuf(previous);
                throw;
            }
            std::cout.rdbuf(previous);
            return buffer.str();
        }

        std::vector<std::string> lines(const std::string& text)
        {
            std::vector<std::string> result;
            std::istringstream in(text);
            for (std::string line; std::getline(in, line);)
            {
                result.push_back(line);
            }
            return result;
        }

        // The lines of `a` that `b` lacks (as multisets), at most `limit`.
        std::string onlyIn(std::vector<std::string> a, std::vector<std::string> b, size_t limit)
        {
            std::sort(a.begin(), a.end());
            std::sort(b.begin(), b.end());
            std::vector<std::string> missing;
            std::set_difference(a.begin(), a.end(), b.begin(), b.end(), std::back_inserter(missing));
            std::string text;
            for (size_t i = 0; i < missing.size() && i < limit; ++i)
            {
                text += "    " + missing[i] + "\n";
            }
            if (missing.size() > limit)
            {
                text += "    ... " + std::to_string(missing.size() - limit) + " more\n";
            }
            return text;
        }

        std::string context(const std::vector<std::string>& all, size_t at)
        {
            std::string text;
            const size_t from = at >= 2 ? at - 2 : 0;
            for (size_t i = from; i < std::min(all.size(), at + 3); ++i)
            {
                text += (i == at ? "  > " : "    ") + all[i] + "\n";
            }
            return text;
        }
    }

    std::string runScriptCaptured(const std::string& scriptPath, bool jitEnabled)
    {
        return captured([&] {
            services::ScriptInterpreter interpreter;
            interpreter.getVM()->setJitEnabled(jitEnabled);
            interpreter.runScript(scriptPath);
        });
    }

    std::string runToReport(const std::string& scriptPath, bool jitEnabled)
    {
        std::ostringstream report;
        const std::string printed = captured([&] {
            services::ScriptInterpreter interpreter;
            interpreter.getVM()->setJitEnabled(jitEnabled);
            try
            {
                interpreter.runScript(scriptPath);
            }
            catch (const std::exception& e)
            {
                diagnostics::DiagnosticRenderer::Options options;
                options.stream = &report;
                options.colorMode = diagnostics::DiagnosticRenderer::ColorMode::Never;
                diagnostics::DiagnosticRenderer(options).render(diagnostics::fromException(e));
            }
        });
        return printed + report.str();
    }

    void requireReport(const std::string& scriptPath, const std::vector<std::string>& expected)
    {
        for (const bool jitEnabled : {true, false})
        {
            const std::string report = runToReport(scriptPath, jitEnabled);
            for (const auto& text : expected)
            {
                if (report.find(text) == std::string::npos)
                    throw std::runtime_error("'" + text + "' is missing" + (jitEnabled ? "" : " (--no-jit)") +
                                             " in:\n" + report);
            }
        }
    }

    std::string runMtcCaptured(const std::string& scriptPath, bool jitEnabled)
    {
        struct TempFile
        {
            fs::path path;
            ~TempFile()
            {
                std::error_code ignored;
                fs::remove(path, ignored);
            }
        } mtc{fs::temp_directory_path() /
              ("parity_" + fs::path(scriptPath).stem().string() + "_" + uniqueSuffix() + ".mtc")};
        {
            services::ScriptInterpreter compiler;
            compiler.compileToFile(scriptPath, mtc.path.string());
        }
        return runScriptCaptured(mtc.path.string(), jitEnabled);
    }

    fs::path installLibraryWithoutSources(const std::string& libraryProject, const fs::path& consumerRoot,
                                          RemoveOnExit& cleanup)
    {
        const fs::path project(libraryProject);
        const fs::path copy = fs::temp_directory_path() /
                              ("parity_" + project.stem().string() + "_" + uniqueSuffix());
        cleanup.paths.push_back(copy);
        fs::create_directories(copy);
        fs::copy(project.parent_path(), copy, fs::copy_options::recursive | fs::copy_options::overwrite_existing);
        const fs::path installed = installLibrary((copy / project.filename()).string(), consumerRoot, cleanup);
        fs::remove_all(copy);
        if (fs::exists(copy))
        {
            throw std::runtime_error("could not remove the library's sources at " + copy.string());
        }
        return installed;
    }

    void requireIdentical(const std::string& what, const std::string& expected, const std::string& actual)
    {
        if (expected == actual)
        {
            return;
        }
        const auto expectedLines = lines(expected);
        const auto actualLines = lines(actual);
        size_t at = 0;
        while (at < expectedLines.size() && at < actualLines.size() && expectedLines[at] == actualLines[at])
        {
            ++at;
        }
        throw std::runtime_error(what + " differs from the source run at line " + std::to_string(at + 1) + " (" +
                                 std::to_string(expectedLines.size()) + " lines vs " +
                                 std::to_string(actualLines.size()) + ").\nSource:\n" + context(expectedLines, at) +
                                 "Other:\n" + context(actualLines, at) +
                                 "Only in the source run:\n" + onlyIn(expectedLines, actualLines, 40) +
                                 "Only in the other run:\n" + onlyIn(actualLines, expectedLines, 40));
    }
}
