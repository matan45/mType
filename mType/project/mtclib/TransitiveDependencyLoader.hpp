#pragma once
#include "MtcLibFormat.hpp"
#include "MtcPathResolver.hpp"
#include "DependencyResolver.hpp"
#include "../../vm/runtime/LibraryLoader.hpp"
#include "../../environment/Environment.hpp"
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <vector>
#include <unordered_map>
#include <unordered_set>
#include <utility>

namespace project::mtclib
{
    /**
     * Loads .mtcLib files with full transitive dependency resolution.
     * Composes LibraryLoader (single-library loading), DependencyResolver
     * (topological sort + cycle detection), and MtcPathResolver (path lookup).
     *
     * Lives in mtype-extensions because DependencyResolver and MtcPathResolver
     * are not accessible from mtype-vm where LibraryLoader resides.
     */
    class TransitiveDependencyLoader
    {
    public:
        // Load a single .mtcLib plus all its transitive dependencies in correct order
        void loadLibraryWithDependencies(
            const std::string& path,
            vm::runtime::VirtualMachine& vm,
            std::shared_ptr<environment::Environment> env);

        // The same for a script that runs (its loadLibrary() native): runs the
        // static initializers of what it loaded too, before it returns. When
        // one of them fails, nothing this call loaded stays, and it throws.
        void loadAndInitialize(
            const std::string& path,
            vm::runtime::VirtualMachine& vm,
            std::shared_ptr<environment::Environment> env);

        // Load multiple .mtcLib files plus all transitive dependencies in correct order
        void loadLibrariesWithDependencies(
            const std::vector<std::string>& paths,
            vm::runtime::VirtualMachine& vm,
            std::shared_ptr<environment::Environment> env);

        // Loads libraries that were read already: all that a compiled program
        // needs (ProgramLibraries). One that is loaded stays as it is; throws
        // when that is another version.
        void loadPrograms(std::vector<MtcLibProgram> libraries, vm::runtime::VirtualMachine& vm,
                          const std::shared_ptr<environment::Environment>& env);

        // Unload a previously loaded library by name.
        // Removes symbols from registries, removes bytecode from VM, frees ownership.
        // Throws if other loaded libraries depend on this one.
        void unloadLibrary(
            const std::string& libraryName,
            vm::runtime::VirtualMachine& vm,
            std::shared_ptr<environment::Environment> env);

        // MYT-556: forgets every library it loaded (an Environment rebuild
        // clears their definitions): their programs leave the VM and their
        // names are no longer loaded, so they can be loaded again.
        void releaseAll(vm::runtime::VirtualMachine& vm, environment::Environment& env);

        // MYT-719: called after each load of one or more libraries.
        using LoadedCallback = std::function<void(const std::shared_ptr<environment::Environment>&)>;
        void setLoadedCallback(LoadedCallback callback) { onLoaded = std::move(callback); }

        // Add additional search path for transitive dependency resolution
        void addSearchPath(const std::string& path);

        // Get the path resolver (for configuration)
        MtcPathResolver& getPathResolver() { return pathResolver; }

        // MYT-757: the folders where the libraries of the running program are.
        // Asked when a library that it loads needs another.
        using ProgramFolders = std::function<std::vector<std::string>()>;
        void setProgramFolders(ProgramFolders folders) { programFolders = std::move(folders); }

    private:
        MtcPathResolver pathResolver;
        DependencyResolver dependencyResolver;
        vm::runtime::LibraryLoader libraryLoader;
        LoadedCallback onLoaded;
        ProgramFolders programFolders;

        // Owns loaded MtcLibPrograms to keep BytecodeProgram pointers alive.
        // The VM stores raw pointers to BytecodePrograms, so these must outlive
        // VM execution. Stored here rather than in LibraryLoader because the
        // reference-based loadLibrary overload does not take ownership.
        std::vector<std::unique_ptr<MtcLibProgram>> ownedPrograms;

        // Maps library name -> the raw pointer that was passed to vm.addLoadedProgram().
        // Needed because the pointer identity must match exactly for removal.
        std::unordered_map<std::string, const vm::bytecode::BytecodeProgram*> vmProgramPointers;

        // The index of a library in ownedPrograms; none when it is not there.
        std::optional<size_t> findOwned(const std::string& libraryName) const;

        // A loaded library that depends on this one; empty when none does.
        std::string findDependent(const std::string& libraryName, const environment::Environment& env) const;

        // Unloads a library that did not get ready, with everything that
        // depends on it. Nothing can refuse this: no code of it has run but
        // its initializers.
        void discardLibrary(const std::string& libraryName, vm::runtime::VirtualMachine& vm,
                            const std::shared_ptr<environment::Environment>& env);
        void discardLibraries(const std::vector<std::string>& loaded, vm::runtime::VirtualMachine& vm,
                              const std::shared_ptr<environment::Environment>& env);

        // Takes a library that may go out of the environment and the VM.
        void removeLibrary(size_t index, vm::runtime::VirtualMachine& vm,
                           const std::shared_ptr<environment::Environment>& env);

        // Runs the initializers of the library that have not run, after those
        // of its dependencies; throws with the name of the library whose
        // initializer fails, or waits in another task. `visited`: the
        // libraries dealt with.
        void initializeLibrary(const std::string& libraryName, vm::runtime::VirtualMachine& vm,
                               std::unordered_set<std::string>& visited) const;

        // Loads the library and what it depends on, unless they are loaded.
        struct LoadResult
        {
            std::string library;              // its name
            std::vector<std::string> loaded;  // what this call loaded
        };
        LoadResult loadWithDependencies(const std::string& path, vm::runtime::VirtualMachine& vm,
                                        const std::shared_ptr<environment::Environment>& env);

        // Collect a library and its transitive deps into the map (by name)
        static void collectDependencies(
            const MtcPathResolver& places,
            const std::string& libraryName,
            const std::string& versionConstraint,
            std::unordered_map<std::string, MtcLibProgram>& collected,
            std::shared_ptr<environment::Environment> env);

        // Load collected libraries in topological order via DependencyResolver
        // and returns their names. When one is refused, none stays.
        std::vector<std::string> loadInOrder(
            std::unordered_map<std::string, MtcLibProgram>& collected,
            vm::runtime::VirtualMachine& vm,
            std::shared_ptr<environment::Environment> env);

        // For a library that a program loaded before by the same host brought.
        void requireLoadedVersion(const MtcLibMetadata& needed) const;

        // Says which of the loaded libraries was compiled with another build
        // of one it uses.
        void warnOfRebuilt(const std::vector<std::string>& loaded) const;
    };
}
