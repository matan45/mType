#include "PackageManagerTestSuite.hpp"
#include "../testFramework/TestTempDir.hpp"
#include "Lockfile.hpp"
#include "MtModulesManager.hpp"
#include "PackageInstaller.hpp"
#include "PackageManifest.hpp"
#include "Publish.hpp"
#include <filesystem>
#include <fstream>
#include <iterator>
#include <map>
#include <stdexcept>
#include <string>
#include <system_error>
#include <unordered_map>
#include <utility>
#include <vector>

// MYT-757: which packages change their version when a project and the registry
// have changed. Each test has a registry of its own.
namespace tests::testSuite
{
    using namespace testFramework;
    namespace fs = std::filesystem;

    namespace
    {
        using Wanted = std::vector<packagemanager::PackageDependency>;
        using Needs = std::unordered_map<std::string, std::string>;

        class LockedProject
        {
        public:
            explicit LockedProject(const std::string& name) : folder(TestTempDir::path() / ("_mtype_pkg_locked_" + name))
            {
                fs::remove_all(folder);
                fs::create_directories(folder / "app");
            }
            ~LockedProject()
            {
                std::error_code ignored;
                fs::remove_all(folder, ignored);
            }

            void publish(const std::string& name, const std::string& version, const Needs& needs = {},
                         const std::string& source = "") const
            {
                const fs::path files = folder / "registry" / name / version;
                fs::create_directories(files / "src");
                packagemanager::PackageManifest manifest;
                manifest.name = name;
                manifest.version = version;
                manifest.dependencies = needs;
                std::ofstream(files / "mtpkg.json") << manifest.toJson();
                std::ofstream(files / "src" / "Main.mt") << "// " << name << " " << version << source << "\n";
            }

            void install(const Wanted& wanted, bool force = false)
            {
                declared = wanted;
                auto installer = newInstaller();
                installer.setForceResolve(force);
                requireSuccess(installer.install(declared));
            }
            void add(const std::string& name, const std::string& range)
            {
                requireSuccess(newInstaller().addPackage({name, range, ""}, declared));
            }
            void remove(const std::string& name) { requireSuccess(newInstaller().removePackage(name, declared)); }

            // The command fails with all of `texts` in the error, and changes nothing.
            void requireRefused(const Wanted& wanted, const std::vector<std::string>& texts) const
            {
                const std::string before = textOf("app/mtproj.lock");
                const auto result = newInstaller().install(wanted);
                if (result.success) throw std::runtime_error("the installer should fail");
                for (const auto& text : texts)
                {
                    if (result.errors.front().find(text) == std::string::npos)
                    {
                        throw std::runtime_error("expected '" + text + "' in: " + result.errors.front());
                    }
                }
                if (textOf("app/mtproj.lock") != before) throw std::runtime_error("the lock file was changed");
            }

            // In mt_modules, and in the lock file: "name version, ", sorted.
            void requireVersions(const std::string& expected, const std::string& when) const
            {
                std::map<std::string, std::string> installed;
                const packagemanager::MtModulesManager modules((folder / "app").string());
                for (const auto& name : modules.getInstalledPackages())
                {
                    installed[name] = modules.getInstalledManifest(name)->version;
                }
                std::map<std::string, std::string> locked;
                const auto lockfile = packagemanager::Lockfile::loadFromFile((folder / "app/mtproj.lock").string());
                for (const auto& [name, package] : lockfile.packages) locked[name] = package.version;
                requireList(expected, installed, "mt_modules " + when);
                requireList(expected, locked, "mtproj.lock " + when);
            }

            std::string textOf(const std::string& file) const
            {
                std::ifstream in(folder / file, std::ios::binary);
                return {std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
            }

            const fs::path folder;

        private:
            // One for each command, as mtpm has.
            packagemanager::PackageInstaller newInstaller() const
            {
                return {(folder / "app").string(), (folder / "registry").string()};
            }

            static void requireList(const std::string& expected, const std::map<std::string, std::string>& packages,
                                    const std::string& where)
            {
                std::string list;
                for (const auto& [name, version] : packages) list += (list.empty() ? "" : ", ") + name + " " + version;
                if (list != expected) throw std::runtime_error(where + ": expected '" + expected + "', got '" + list + "'");
            }

            static void requireSuccess(const packagemanager::InstallResult& result)
            {
                if (!result.success) throw std::runtime_error("the installer failed: " + result.errors.front());
            }

            Wanted declared;
        };

        const Wanted kAppNeeds = {{"a", "^1.0.0", ""}, {"b", "^1.0.0", ""}};

        // a, b and d (b needs it) are locked at 1.0.0; newer ones came later.
        void installAndPublishNewer(LockedProject& project)
        {
            for (const std::string version : {"1.0.0", "1.1.0"})
            {
                project.publish("a", version);
                project.publish("b", version, {{"d", "^1.0.0"}});
                project.publish("d", version);
                if (version == "1.0.0") project.install(kAppNeeds);
            }
            project.publish("a", "2.0.0");
            project.install(kAppNeeds);
            project.requireVersions("a 1.0.0, b 1.0.0, d 1.0.0", "after a second install");
        }

        void checkOthersStay()
        {
            LockedProject project("others");
            installAndPublishNewer(project);
            project.publish("c", "1.0.0", {{"d", "^1.0.0"}});
            project.add("c", "^1.0.0");
            project.requireVersions("a 1.0.0, b 1.0.0, c 1.0.0, d 1.0.0", "after add c");
            project.install({{"a", "^2.0.0", ""}, {"b", "^1.0.0", ""}, {"c", "^1.0.0", ""}});
            project.requireVersions("a 2.0.0, b 1.0.0, c 1.0.0, d 1.0.0", "after a new range for a");
            project.remove("a");
            project.requireVersions("b 1.0.0, c 1.0.0, d 1.0.0", "after remove a");
            project.remove("b");
            project.requireVersions("c 1.0.0, d 1.0.0", "after remove b, which needs d as c does");
        }

        void checkNamedPackageMoves()
        {
            LockedProject project("named");
            installAndPublishNewer(project);
            project.add("a", "latest");
            project.requireVersions("a 2.0.0, b 1.0.0, d 1.0.0", "after add a@latest");
            project.add("d", "^1.0.0");  // locked already, because of b
            project.requireVersions("a 2.0.0, b 1.0.0, d 1.1.0", "after add d");
        }

        void checkForceMovesAll()
        {
            LockedProject project("force");
            installAndPublishNewer(project);
            project.install(kAppNeeds, true);
            project.requireVersions("a 1.1.0, b 1.1.0, d 1.1.0", "after --force-resolve");
        }

        // c does not take the locked d: another d fits b and c, and is all that changes.
        void checkConflictMovesNeeded()
        {
            LockedProject project("needed");
            installAndPublishNewer(project);
            project.publish("d", "1.2.0");
            project.publish("d", "2.0.0");
            project.publish("c", "1.0.0", {{"d", ">=1.1.0"}});
            project.add("c", "^1.0.0");
            project.requireVersions("a 1.0.0, b 1.0.0, c 1.0.0, d 1.2.0", "after add c, which needs a newer d");
        }

        // No d fits the locked b and c: b changes too. e takes any d, and stays.
        void checkConflictMovesNeeding()
        {
            LockedProject project("needing");
            for (const std::string version : {"1.0.0", "1.1.0"})
            {
                project.publish("a", version);
                project.publish("b", version, {{"d", version}});
                project.publish("e", version, {{"d", ">=1.0.0"}});
                project.publish("d", version);
                if (version == "1.0.0") project.install({{"a", "^1", ""}, {"e", "^1", ""}, {"b", "^1", ""}});
            }
            project.publish("c", "1.0.0", {{"d", "^1.1.0"}});
            project.add("c", "^1.0.0");
            project.requireVersions("a 1.0.0, b 1.1.0, c 1.0.0, d 1.1.0, e 1.0.0", "after add c, which needs another d");
        }

        // The package that asks for d is one that the locked b needs.
        void checkConflictBelow()
        {
            LockedProject project("below");
            project.publish("d", "1.0.0");
            project.publish("d", "2.0.0");
            project.publish("m", "1.0.0", {{"d", "^1.0.0"}});
            project.publish("b", "1.0.0", {{"m", "1.0.0"}});
            project.install({{"b", "^1", ""}});
            project.publish("m", "2.0.0", {{"d", "^2.0.0"}});
            project.publish("b", "1.1.0", {{"m", "2.0.0"}});
            project.publish("c", "1.0.0", {{"d", "^2.0.0"}});
            project.add("c", "^1");
            project.requireVersions("b 1.1.0, c 1.0.0, d 2.0.0, m 2.0.0", "after add c, which needs the next d");
        }

        void checkImpossible()
        {
            LockedProject project("impossible");
            installAndPublishNewer(project);
            project.publish("d", "2.0.0");
            project.publish("c", "1.0.0", {{"d", "^2.0.0"}});
            Wanted wanted = kAppNeeds;
            wanted.push_back({"c", "^1.0.0", ""});
            project.requireRefused(wanted, {"Version conflict for package 'd':", "\n  b 1.1.0 asks for ^1.0.0",
                                            "\n  c 1.0.0 asks for ^2.0.0"});
            project.requireRefused({{"a", "^7.0.0", ""}, {"b", "^1.0.0", ""}}, {"No version of package 'a'", "^7.0.0"});
            project.publish("e", "1.0.0", {{"d", ""}});
            project.requireRefused({{"e", "^1.0.0", ""}}, {"Package 'e' 1.0.0 needs 'd': Invalid version range ''"});
            project.requireVersions("a 1.0.0, b 1.0.0, d 1.0.0", "after commands that failed");
        }

        // Without a lock file: one d for both, whoever comes first.
        void checkSharedNeed()
        {
            const Wanted wanted = {{"b", "1.0.0", ""}, {"c", "1.0.0", ""}};
            for (const Wanted& order : {wanted, Wanted{wanted[1], wanted[0]}})
            {
                LockedProject project("shared");
                for (const std::string version : {"1.0.0", "1.1.0", "2.0.0"}) project.publish("d", version);
                project.publish("b", "1.0.0", {{"d", ">=1.0.0"}});
                project.publish("c", "1.0.0", {{"d", "^1.0.0"}});
                project.install(order);
                project.requireVersions("b 1.0.0, c 1.0.0, d 1.1.0", "with " + order[0].name + " first");
            }
        }

        // From the registry of `mtpm publish`, as any other version.
        void checkSuffixes()
        {
            LockedProject project("suffixes");
            const fs::path source = project.folder / "source";
            fs::create_directories(source);
            for (const std::string version : {"1.0.0", "1.1.0-rc.2", "1.1.0-rc.10"})
            {
                std::ofstream(source / "mtpkg.json") << "{\"name\": \"a\", \"version\": \"" << version << "\"}";
                packagemanager::PublishOptions options;
                options.projectDir = source.string();
                const auto result = packagemanager::publish((project.folder / "registry").string(), options, {});
                if (!result.success) throw std::runtime_error("publish failed: " + result.errors.front());
            }
            project.publish("b", "0.1.0-beta");
            project.install({{"a", ">=1.0.0", ""}});
            project.requireVersions("a 1.0.0", "with a range");
            project.install({{"a", "1.1.0-rc.2", ""}});
            project.requireVersions("a 1.1.0-rc.2", "with that version");
            project.add("b", "latest");
            project.requireVersions("a 1.1.0-rc.2, b 0.1.0-beta", "after add b, which has no other version");
            project.add("a", "latest");
            project.requireVersions("a 1.0.0, b 0.1.0-beta", "after add a@latest");
            project.requireRefused({{"a", "1.1.0-rc.3", ""}}, {"No version of package 'a' satisfies range: 1.1.0-rc.3"});
        }

        void checkChangedFiles()
        {
            LockedProject project("files");
            installAndPublishNewer(project);
            project.publish("a", "1.0.0", {}, ", published again");
            Wanted wanted = kAppNeeds;
            wanted.push_back({"d", "^1.0.0", ""});
            project.requireRefused(wanted, {"Integrity mismatch for a@1.0.0", "--force-resolve"});

            project.add("a", "1.0.0");
            project.requireVersions("a 1.0.0, b 1.0.0, d 1.0.0", "after add a, published again");
            if (project.textOf("app/mt_modules/@a/src/Main.mt") != project.textOf("registry/a/1.0.0/src/Main.mt"))
            {
                throw std::runtime_error("add kept the files of before");
            }

            fs::remove_all(project.folder / "registry/b/1.0.0");
            project.requireRefused(kAppNeeds, {"b@1.0.0 not found", "The lockfile has this version", "--force-resolve"});
        }
    }

    void PackageManagerTestSuite::setupLockedVersionTests()
    {
        const auto add = [this](const std::string& name, void (*check)()) {
            addCallbackTest("MYT-757 Locked versions: " + name, "", [check](services::ScriptAPI&) { check(); });
        };
        add("the other packages keep them", checkOthersStay);
        add("the package that is added is looked up", checkNamedPackageMoves);
        add("--force-resolve looks all up", checkForceMovesAll);
        add("a conflict changes the package it is about", checkConflictMovesNeeded);
        add("a conflict changes those that ask for the package", checkConflictMovesNeeding);
        add("a conflict changes what leads to the package", checkConflictBelow);
        add("what cannot be resolved changes nothing", checkImpossible);
        add("ranges that are asked for together", checkSharedNeed);
        add("versions with a suffix", checkSuffixes);
        add("a version with other files", checkChangedFiles);
    }
}
