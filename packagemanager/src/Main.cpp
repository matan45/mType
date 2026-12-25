#include "PackageInstaller.hpp"
#include "PackageManifest.hpp"
#include "PackageName.hpp"
#include "PackageRegistry.hpp"
#include "Publish.hpp"
#include "SemVer.hpp"
#include "../../mType/version/Version.hpp"
#include "../../mType/project/ProjectConfigParser.hpp"
#include "../../mType/project/ProjectConfig.hpp"
#include "../../mType/project/ProjectNames.hpp"
#include "../../mType/project/XmlEntityCodec.hpp"
#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <filesystem>

static void printUsage(const char* argv0)
{
    std::cout << "mtpm - mType Package Manager\n\n";
    std::cout << "Usage:\n";
    std::cout << "  " << argv0 << " install [project.mtproj] [--force-resolve]        - Install all dependencies\n";
    std::cout << "  " << argv0 << " add <pkg>@<ver> [--source github:user/repo]      - Add a package\n";
    std::cout << "  " << argv0 << " remove <pkg> [.mtproj]                            - Remove a package\n";
    std::cout << "  " << argv0 << " list [.mtproj]                                    - List installed packages\n";
    std::cout << "  " << argv0 << " init <name> <version>                             - Create mtpkg.json\n";
    std::cout << "  " << argv0 << " publish [--force] [--git-tag] [dir]               - Publish package to local registry\n";
    std::cout << "  " << argv0 << " --help                                            - Show this help\n";
    std::cout << "  " << argv0 << " --version                                         - Print version\n";
    std::cout << "\nSource formats:\n";
    std::cout << "  github:user/repo                  - GitHub shorthand\n";
    std::cout << "  https://github.com/user/repo.git  - Full git URL\n";
    std::cout << "\nExamples:\n";
    std::cout << "  " << argv0 << " add mathlib@^1.0.0 --source github:matan45/mathlib\n";
    std::cout << "  " << argv0 << " install\n";
}

static std::string findMtproj(const std::string& explicitPath)
{
    if (!explicitPath.empty())
    {
        return explicitPath;
    }

    project::ProjectConfigParser parser;
    auto found = parser.findProject(".");
    if (!found)
    {
        std::cerr << "Error: No .mtproj file found in current directory or parents\n";
        std::exit(1);
    }
    return *found;
}

static std::vector<packagemanager::PackageDependency> parseDependenciesFromMtproj(
    const std::string& mtprojPath)
{
    std::vector<packagemanager::PackageDependency> deps;

    // A project that cannot be read has no list to install, or to remove by.
    try
    {
        project::ProjectConfigParser parser;
        auto config = parser.parse(mtprojPath);

        for (const auto& projDep : config->dependencies.packages)
        {
            packagemanager::PackageDependency dep;
            dep.name = projDep.name;
            dep.versionRange = projDep.versionRange;
            dep.source = projDep.source;
            deps.push_back(dep);
        }
    }
    catch (const std::exception& e)
    {
        std::cerr << "Error: Failed to parse .mtproj dependencies: " << e.what() << "\n";
        std::exit(1);
    }

    return deps;
}

// Checked before it goes into the .mtproj, which no command could read then.
static bool canBeAdded(const std::string& name, const std::string& version)
{
    const std::string problem = project::ProjectNames::problemWithVersionRange(version);
    if (!packagemanager::isValidPackageName(name))
    {
        std::cerr << "Error: Package name '" << name << "' may have letters, digits, '_' and '-' only\n";
    }
    else if (!problem.empty())
    {
        std::cerr << "Error: Package version '" << version << "' " << problem << "\n";
    }
    else return true;
    return false;
}

static void insertDependencyIntoMtproj(const std::string& mtprojPath,
                                        const std::string& name,
                                        const std::string& version,
                                        const std::string& source = "")
{
    std::ifstream inFile(mtprojPath);
    std::stringstream buffer;
    buffer << inFile.rdbuf();
    std::string content = buffer.str();
    inFile.close();

    // Ensure <Dependencies> section exists
    if (content.find("<Dependencies>") == std::string::npos)
    {
        size_t insertPos = content.find("</Project>");
        if (insertPos == std::string::npos)
        {
            std::cerr << "Error: Invalid .mtproj format\n";
            return;
        }
        std::string depsSection = "  <Dependencies>\n  </Dependencies>\n";
        content.insert(insertPos, depsSection);
    }

    // Insert <Package> before </Dependencies>
    size_t pos = content.find("</Dependencies>");
    if (pos != std::string::npos)
    {
        std::string entry = "    <Package Name=\"" + project::XmlEntityCodec::escape(name) +
                            "\" Version=\"" + project::XmlEntityCodec::escape(version) + "\"";
        if (!source.empty())
        {
            entry += " Source=\"" + project::XmlEntityCodec::escape(source) + "\"";
        }
        entry += " />\n  ";
        content.insert(pos, entry);
    }

    std::ofstream outFile(mtprojPath);
    outFile << content;
}

// False when the project does not have it.
static bool removeDependencyFromMtproj(const std::string& mtprojPath,
                                        const std::string& name)
{
    std::ifstream inFile(mtprojPath);
    std::stringstream buffer;
    buffer << inFile.rdbuf();
    std::string content = buffer.str();
    inFile.close();

    // Find each <Package .../> tag and check if it contains Name="name"
    // Match the escaped form insertDependencyIntoMtproj writes.
    std::string nameAttr = "Name=\"" + project::XmlEntityCodec::escape(name) + "\"";
    size_t searchPos = 0;
    bool found = false;

    while ((searchPos = content.find("<Package", searchPos)) != std::string::npos)
    {
        size_t tagEnd = content.find("/>", searchPos);
        if (tagEnd == std::string::npos) break;

        std::string tag = content.substr(searchPos, tagEnd + 2 - searchPos);
        if (tag.find(nameAttr) != std::string::npos)
        {
            // Found the right tag — remove it including surrounding whitespace/newline
            size_t removeStart = searchPos;
            size_t removeEnd = tagEnd + 2;

            // Extend backward to consume leading whitespace on the line
            while (removeStart > 0 && (content[removeStart - 1] == ' ' || content[removeStart - 1] == '\t'))
            {
                --removeStart;
            }
            // Extend forward to consume trailing newline
            if (removeEnd < content.size() && content[removeEnd] == '\n') ++removeEnd;

            content.erase(removeStart, removeEnd - removeStart);
            found = true;
            break;
        }

        searchPos = tagEnd + 2;
    }

    if (!found)
    {
        std::cerr << "Error: Package '" << name << "' not found in .mtproj\n";
        return false;
    }

    std::ofstream outFile(mtprojPath);
    outFile << content;
    return true;
}

static void printErrors(const packagemanager::InstallResult& result)
{
    for (const auto& error : result.errors)
    {
        std::cerr << "  Error: " << error << "\n";
    }
}

int main(int argc, char* argv[])
{
    if (argc < 2)
    {
        printUsage(argv[0]);
        return 1;
    }

    std::string command = argv[1];

    if (command == "--help" || command == "-h")
    {
        printUsage(argv[0]);
        return 0;
    }

    if (command == "--version" || command == "-v")
    {
        std::cout << "mtpm " << mType::version::getVersionString() << "\n";
        return 0;
    }

    std::string registryRoot = packagemanager::PackageRegistry::getDefaultRegistryRoot();

    // Handle: install [.mtproj] [--force-resolve]
    if (command == "install")
    {
        std::string mtprojArg;
        bool forceResolve = false;
        for (int i = 2; i < argc; ++i)
        {
            std::string a = argv[i];
            if (a == "--force-resolve") forceResolve = true;
            else if (a[0] != '-') mtprojArg = a;
        }

        std::string mtprojPath = findMtproj(mtprojArg);
        std::string projectRoot = std::filesystem::path(mtprojPath).parent_path().string();

        std::cout << "Loading project: " << mtprojPath << "\n";

        auto deps = parseDependenciesFromMtproj(mtprojPath);
        if (deps.empty())
        {
            std::cout << "No dependencies declared in <Dependencies> section\n";
        }
        else
        {
            std::cout << "Resolving " << deps.size() << " dependencies...\n";
        }

        packagemanager::PackageInstaller installer(projectRoot, registryRoot);
        installer.setProgressCallback([](const std::string& msg) {
            std::cout << msg << "\n";
        });
        installer.setForceResolve(forceResolve);

        auto result = installer.install(deps);

        std::cout << "\nInstall " << (result.success ? "succeeded" : "failed") << "\n";
        std::cout << "  Installed: " << result.installed << "\n";
        std::cout << "  Up to date: " << result.upToDate << "\n";
        if (result.removed > 0)
        {
            std::cout << "  Removed: " << result.removed << "\n";
        }

        printErrors(result);

        return result.success ? 0 : 1;
    }

    // Handle: add <pkg>@<version> [--source github:user/repo] [.mtproj]
    if (command == "add")
    {
        if (argc < 3)
        {
            std::cerr << "Usage: " << argv[0] << " add <package>@<version> [--source github:user/repo] [.mtproj]\n";
            return 1;
        }

        std::string pkgSpec = argv[2];
        size_t atPos = pkgSpec.find('@', 1);  // a name may start with one, to be refused by name
        if (atPos == std::string::npos)
        {
            std::cerr << "Error: Package specification must be name@version (e.g., mathlib@^1.0.0)\n";
            return 1;
        }

        std::string name = pkgSpec.substr(0, atPos);
        std::string version = pkgSpec.substr(atPos + 1);
        if (!canBeAdded(name, version)) return 1;
        std::string source;
        std::string mtprojPath;

        // Parse remaining args for --source and .mtproj path
        for (int i = 3; i < argc; ++i)
        {
            std::string arg = argv[i];
            if (arg == "--source" && i + 1 < argc)
            {
                source = argv[++i];
            }
            else if (arg[0] != '-')
            {
                mtprojPath = arg;
            }
        }

        mtprojPath = findMtproj(mtprojPath);
        std::string projectRoot = std::filesystem::path(mtprojPath).parent_path().string();

        if (!source.empty())
        {
            std::cout << "Adding " << name << "@" << version << " from " << source << "...\n";
        }
        else
        {
            std::cout << "Adding " << name << "@" << version << "...\n";
        }

        // Update .mtproj
        insertDependencyIntoMtproj(mtprojPath, name, version, source);

        // Install
        auto deps = parseDependenciesFromMtproj(mtprojPath);
        packagemanager::PackageInstaller installer(projectRoot, registryRoot);
        installer.setProgressCallback([](const std::string& msg) {
            std::cout << msg << "\n";
        });

        auto result = installer.install(deps);

        std::cout << "\n" << (result.success ? "Added" : "Failed to add")
                  << " " << name << "@" << version << "\n";
        printErrors(result);

        return result.success ? 0 : 1;
    }

    // Handle: remove <pkg> [.mtproj]
    if (command == "remove")
    {
        if (argc < 3)
        {
            std::cerr << "Usage: " << argv[0] << " remove <package> [.mtproj]\n";
            return 1;
        }

        std::string name = argv[2];
        std::string mtprojPath = findMtproj(argc >= 4 ? argv[3] : "");
        std::string projectRoot = std::filesystem::path(mtprojPath).parent_path().string();

        std::cout << "Removing " << name << "...\n";

        // Update .mtproj
        if (!removeDependencyFromMtproj(mtprojPath, name)) return 1;

        auto deps = parseDependenciesFromMtproj(mtprojPath);
        packagemanager::PackageInstaller installer(projectRoot, registryRoot);
        installer.setProgressCallback([](const std::string& msg) {
            std::cout << msg << "\n";
        });

        auto result = installer.removePackage(name, deps);

        std::cout << "\n" << (result.success ? "Removed" : "Failed to remove") << " " << name << "\n";
        printErrors(result);
        return result.success ? 0 : 1;
    }

    // Handle: list [.mtproj]
    if (command == "list")
    {
        std::string mtprojPath = findMtproj(argc >= 3 ? argv[2] : "");
        std::string projectRoot = std::filesystem::path(mtprojPath).parent_path().string();

        packagemanager::MtModulesManager mgr(projectRoot);
        auto installed = mgr.getInstalledPackages();

        if (installed.empty())
        {
            std::cout << "No packages installed\n";
        }
        else
        {
            std::cout << "Installed packages:\n";
            for (const auto& pkg : installed)
            {
                std::cout << "  @" << pkg << "\n";
            }
        }

        return 0;
    }

    // Handle: init <name> <version>
    if (command == "init")
    {
        if (argc < 4)
        {
            std::cerr << "Usage: " << argv[0] << " init <name> <version>\n";
            return 1;
        }

        std::string name = argv[2];
        std::string version = argv[3];

        if (std::filesystem::exists("mtpkg.json"))
        {
            std::cerr << "Error: mtpkg.json already exists\n";
            return 1;
        }

        packagemanager::PackageManifest manifest;
        manifest.name = name;
        manifest.version = version;
        manifest.sourceDir = "src";

        std::ofstream outFile("mtpkg.json");
        outFile << manifest.toJson();
        outFile.close();

        std::cout << "Created mtpkg.json for " << name << "@" << version << "\n";
        return 0;
    }

    // Handle: publish [--force] [--git-tag] [dir]
    if (command == "publish")
    {
        packagemanager::PublishOptions opts;
        opts.projectDir = ".";
        for (int i = 2; i < argc; ++i)
        {
            std::string a = argv[i];
            if (a == "--force") opts.force = true;
            else if (a == "--git-tag") opts.gitTag = true;
            else if (a[0] != '-') opts.projectDir = a;
        }

        auto result = packagemanager::publish(registryRoot, opts,
            [](const std::string& msg) { std::cout << msg << "\n"; });

        for (const auto& e : result.errors)
        {
            std::cerr << "Error: " << e << "\n";
        }
        return result.success ? 0 : 1;
    }

    std::cerr << "Unknown command: " << command << "\n";
    printUsage(argv[0]);
    return 1;
}
