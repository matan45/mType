#include "MainCommands.hpp"

#include "../ErrorReporting.hpp"
#include "../../project/ProjectConfigParser.hpp"
#include "../../project/ProjectNames.hpp"
#include "../../project/XmlEntityCodec.hpp"

#include <exception>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>

namespace runMain::commands
{
    namespace
    {
        // --add writes the pattern XML-escaped (MYT-469). Also accept the raw
        // spelling so hand-written entries that are valid XML without escaping,
        // such as <Include>src/Tom's/*.mt</Include>, can still be removed.
        size_t findIncludeEntry(const std::string& content, const std::string& pattern, size_t& matchLength)
        {
            const std::string escaped = "<Include>" + project::XmlEntityCodec::escape(pattern) + "</Include>";
            const size_t escapedPos = content.find(escaped);
            if (escapedPos != std::string::npos)
            {
                matchLength = escaped.length();
                return escapedPos;
            }

            const std::string raw = "<Include>" + pattern + "</Include>";
            if (raw == escaped)
            {
                return std::string::npos;
            }
            matchLength = raw.length();
            return content.find(raw);
        }

        // The file gets this name (MYT-757).
        bool canBeName(const std::string& what, const std::string& name)
        {
            const std::string problem = project::ProjectNames::problemWithName(name);
            if (!problem.empty()) std::cerr << "Error: " << what << " name '" << name << "' " << problem << "\n";
            return problem.empty();
        }
    }

    std::optional<int> handleInitCommand(int argc, char* argv[])
    {
        if (argc < 4 || std::string(argv[1]) != "--init")
        {
            return std::nullopt;
        }

        std::string projectName = argv[2];
        std::string includePath = argv[3];

        if (!canBeName("Project", projectName)) return 1;

        std::string filename = projectName + ".mtproj";

        if (std::filesystem::exists(filename))
        {
            std::cerr << "Error: " << filename << " already exists\n";
            return 1;
        }

        std::ofstream outFile(filename);
        if (!outFile)
        {
            std::cerr << "Error: Could not create " << filename << "\n";
            return 1;
        }

        outFile << "<Project Name=\"" << project::XmlEntityCodec::escape(projectName) << "\" Version=\"1.0.0\">\n";
        outFile << "  <Source>\n";
        outFile << "    <Include>" << project::XmlEntityCodec::escape(includePath) << "</Include>\n";
        outFile << "  </Source>\n";
        outFile << "  <Output Directory=\"build\" />\n";
        outFile << "  <Imports>\n";
        outFile << "  </Imports>\n";
        outFile << "</Project>\n";

        outFile.close();
        std::cout << "Created " << filename << "\n";

        // Scaffold a main.mt entry-point file derived from the include pattern.
        // Wildcard pattern -> directory prefix + main.mt; non-glob -> verbatim.
        std::filesystem::path mainPath;
        auto firstWild = includePath.find_first_of("*?");
        if (firstWild == std::string::npos)
        {
            mainPath = includePath;
        }
        else
        {
            std::string before = includePath.substr(0, firstWild);
            while (!before.empty() && (before.back() == '/' || before.back() == '\\'))
            {
                before.pop_back();
            }
            mainPath = before.empty()
                ? std::filesystem::path("main.mt")
                : std::filesystem::path(before) / "main.mt";
        }

        if (mainPath.extension() == ".mt" && !std::filesystem::exists(mainPath))
        {
            auto parent = mainPath.parent_path();
            if (!parent.empty())
            {
                std::filesystem::create_directories(parent);
            }
            std::ofstream mainFile(mainPath);
            if (mainFile)
            {
                mainFile << "@EntryPoint\n";
                mainFile << "class App {\n";
                mainFile << "    public static function main(string[] args): void {\n";
                mainFile << "    }\n";
                mainFile << "}\n";
                mainFile.close();
                std::cout << "Created " << mainPath.string() << "\n";
            }
        }

        return 0;
    }

    std::optional<int> handleInitWorkspaceCommand(int argc, char* argv[])
    {
        if (argc < 3 || std::string(argv[1]) != "--init-workspace")
        {
            return std::nullopt;
        }

        std::string workspaceName = argv[2];
        if (!canBeName("Workspace", workspaceName)) return 1;
        std::string filename = workspaceName + ".mtworkspace";

        if (std::filesystem::exists(filename))
        {
            std::cerr << "Error: " << filename << " already exists\n";
            return 1;
        }

        std::ofstream outFile(filename);
        if (!outFile)
        {
            std::cerr << "Error: Could not create " << filename << "\n";
            return 1;
        }

        outFile << "<Workspace Name=\"" << project::XmlEntityCodec::escape(workspaceName) << "\" Version=\"1.0.0\">\n";
        outFile << "  <Members>\n";

        // Add any member paths provided as extra arguments
        for (int i = 3; i < argc; ++i)
        {
            outFile << "    <Member Path=\"" << project::XmlEntityCodec::escape(argv[i]) << "\" />\n";
        }

        outFile << "  </Members>\n";
        outFile << "  <Output Directory=\"build\" />\n";
        outFile << "</Workspace>\n";

        outFile.close();

        std::cout << "Created " << filename << "\n";
        return 0;
    }

    std::optional<int> handleAddCommand(int argc, char* argv[])
    {
        if (argc < 3 || std::string(argv[1]) != "--add")
        {
            return std::nullopt;
        }

        std::string pattern = argv[2];
        std::string mtprojPath;

        if (argc >= 4)
        {
            mtprojPath = argv[3];
        }
        else
        {
            project::ProjectConfigParser parser;
            auto found = parser.findProject(".");
            if (!found)
            {
                std::cerr << "Error: No .mtproj file found\n";
                return 1;
            }
            mtprojPath = *found;
        }

        try
        {
            std::ifstream inFile(mtprojPath);
            if (!inFile)
            {
                std::cerr << "Error: Could not open " << mtprojPath << "\n";
                return 1;
            }

            std::stringstream buffer;
            buffer << inFile.rdbuf();
            std::string content = buffer.str();
            inFile.close();

            // Find </Source> and insert before it
            std::string searchTag = "</Source>";
            size_t pos = content.find(searchTag);
            if (pos == std::string::npos)
            {
                std::cerr << "Error: Invalid .mtproj format (missing </Source>)\n";
                return 1;
            }

            std::string newInclude = "    <Include>" + project::XmlEntityCodec::escape(pattern) + "</Include>\n  ";
            content.insert(pos, newInclude);

            std::ofstream outFile(mtprojPath);
            outFile << content;
            outFile.close();

            std::cout << "Added include pattern: " << pattern << "\n";
            return 0;
        }
        catch (const std::exception& e)
        {
            runMain::reportException(e);
            return 1;
        }
    }

    std::optional<int> handleRemoveCommand(int argc, char* argv[])
    {
        if (argc < 3 || std::string(argv[1]) != "--remove")
        {
            return std::nullopt;
        }

        std::string pattern = argv[2];
        std::string mtprojPath;

        if (argc >= 4)
        {
            mtprojPath = argv[3];
        }
        else
        {
            project::ProjectConfigParser parser;
            auto found = parser.findProject(".");
            if (!found)
            {
                std::cerr << "Error: No .mtproj file found\n";
                return 1;
            }
            mtprojPath = *found;
        }

        try
        {
            std::ifstream inFile(mtprojPath);
            if (!inFile)
            {
                std::cerr << "Error: Could not open " << mtprojPath << "\n";
                return 1;
            }

            std::stringstream buffer;
            buffer << inFile.rdbuf();
            std::string content = buffer.str();
            inFile.close();

            // Find and remove the include line
            size_t matchLength = 0;
            size_t pos = findIncludeEntry(content, pattern, matchLength);
            if (pos == std::string::npos)
            {
                std::cerr << "Error: Pattern not found in project: " << pattern << "\n";
                return 1;
            }

            // Find the start of the line (go back to newline or start)
            size_t lineStart = pos;
            while (lineStart > 0 && content[lineStart - 1] != '\n')
            {
                --lineStart;
            }

            // Find end of line
            size_t lineEnd = pos + matchLength;
            while (lineEnd < content.length() && content[lineEnd] != '\n')
            {
                ++lineEnd;
            }
            if (lineEnd < content.length())
            {
                ++lineEnd; // Include the newline
            }

            content.erase(lineStart, lineEnd - lineStart);

            std::ofstream outFile(mtprojPath);
            outFile << content;
            outFile.close();

            std::cout << "Removed include pattern: " << pattern << "\n";
            return 0;
        }
        catch (const std::exception& e)
        {
            runMain::reportException(e);
            return 1;
        }
    }
}
