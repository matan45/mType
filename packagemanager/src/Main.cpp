#include "PackageEntries.hpp"
#include "PackageInstaller.hpp"
#include "PackageManifest.hpp"
#include "PackageName.hpp"
#include "PackageRegistry.hpp"
#include "Publish.hpp"
#include "../../mType/version/Version.hpp"
#include "../../mType/project/ProjectConfigParser.hpp"
#include "../../mType/project/ProjectConfig.hpp"
#include "../../mType/project/ProjectNames.hpp"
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

// In bytes: an edit keeps the line ends of the file.
static std::string readFile(const std::string& path)
{
    std::ifstream in(path, std::ios::binary);
    std::stringstream buffer;
    buffer << in.rdbuf();
    return buffer.str();
}

static bool writeFile(const std::string& path, const std::string& text)
{
    std::ofstream out(path, std::ios::binary);
    out << text;
    out.close();
    if (!out) std::cerr << "Error: Cannot write " << path << "\n";
    return !out.fail();
}

static void printErrors(const packagemanager::InstallResult& result)
{
    for (const auto& error : result.errors)
    {
        std::cerr << "  Error: " << error << "\n";
    }
}

static packagemanager::PackageInstaller installerFor(const std::string& mtprojPath, const std::string& registryRoot)
{
    const std::string projectRoot = std::filesystem::path(mtprojPath).parent_path().string();
    packagemanager::PackageInstaller installer(projectRoot, registryRoot);
    installer.setProgressCallback([](const std::string& msg) {
        std::cout << msg << "\n";
    });
    return installer;
}

// add <pkg>@<version> [--source github:user/repo] [.mtproj]
static int addPackage(int argc, char* argv[], const std::string& registryRoot)
{
    const std::string pkgSpec = argv[2];
    const size_t atPos = pkgSpec.find('@', 1);  // a name may start with one, to be refused by name
    if (atPos == std::string::npos)
    {
        std::cerr << "Error: Package specification must be name@version (e.g., mathlib@^1.0.0)\n";
        return 1;
    }

    packagemanager::PackageDependency package{pkgSpec.substr(0, atPos), pkgSpec.substr(atPos + 1), ""};
    if (!canBeAdded(package.name, package.versionRange)) return 1;

    std::string mtprojPath;
    for (int i = 3; i < argc; ++i)
    {
        const std::string arg = argv[i];
        if (arg == "--source" && i + 1 < argc) package.source = argv[++i];
        else if (arg[0] != '-') mtprojPath = arg;
    }
    mtprojPath = findMtproj(mtprojPath);

    const std::string added = package.name + "@" + package.versionRange;
    std::cout << "Adding " << added << (package.source.empty() ? "" : " from " + package.source) << "...\n";

    auto deps = parseDependenciesFromMtproj(mtprojPath);
    const auto result = installerFor(mtprojPath, registryRoot).addPackage(package, deps);
    bool done = result.success;
    if (done)  // a package that cannot be installed does not get into the project
    {
        packagemanager::PackageEntries entries(readFile(mtprojPath));
        entries.set(package);
        done = writeFile(mtprojPath, entries.projectFile());
    }

    std::cout << "\n" << (done ? "Added" : "Failed to add") << " " << added << "\n";
    printErrors(result);
    return done ? 0 : 1;
}

// remove <pkg> [.mtproj]
static int removePackage(int argc, char* argv[], const std::string& registryRoot)
{
    const std::string name = argv[2];
    const std::string mtprojPath = findMtproj(argc >= 4 ? argv[3] : "");
    std::cout << "Removing " << name << "...\n";

    auto deps = parseDependenciesFromMtproj(mtprojPath);
    packagemanager::PackageEntries entries(readFile(mtprojPath));
    if (!entries.remove(name))
    {
        std::cerr << "Error: Package '" << name << "' not found in .mtproj\n";
        return 1;
    }

    const auto result = installerFor(mtprojPath, registryRoot).removePackage(name, deps);
    const bool done = result.success && writeFile(mtprojPath, entries.projectFile());

    std::cout << "\n" << (done ? "Removed" : "Failed to remove") << " " << name << "\n";
    printErrors(result);
    return done ? 0 : 1;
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

        auto installer = installerFor(mtprojPath, registryRoot);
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

        return addPackage(argc, argv, registryRoot);
    }

    // Handle: remove <pkg> [.mtproj]
    if (command == "remove")
    {
        if (argc < 3)
        {
            std::cerr << "Usage: " << argv[0] << " remove <package> [.mtproj]\n";
            return 1;
        }

        return removePackage(argc, argv, registryRoot);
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
