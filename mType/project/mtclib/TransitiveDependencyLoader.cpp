#include "TransitiveDependencyLoader.hpp"
#include "../../environment/registry/ClassDefinition.hpp"
#include "../../environment/registry/ClassRegistry.hpp"
#include "../../environment/registry/InterfaceDefinition.hpp"
#include "../../environment/registry/InterfaceRegistry.hpp"
#include "../../errors/ScriptException.hpp"
#include "../../errors/UserException.hpp"
#include "../../services/ParentRelinker.hpp"
#include <cstddef>
#include <filesystem>
#include <iostream>
#include "MtcLibSerializer.hpp"
#include "ProgramLibraries.hpp"
#include "SharedDefinitions.hpp"
#include <stdexcept>

namespace project::mtclib
{
    namespace
    {
        // MYT-663: import aliases are more registry names of a library's
        // definitions; unloading it must not leave them reachable. The
        // definitions' own names are gone, and with them what services held
        // (Environment::removeClass), so only the names are left to remove.
        void removeAliases(environment::Environment& env, const std::string& libraryName)
        {
            const auto isOwn = [&](const auto& definition) {
                return definition && definition->getOrigin().library == libraryName;
            };
            const auto classes = env.getClassRegistry();
            for (const auto& name : classes->getAllItemNames()) {
                if (isOwn(classes->findClass(name))) classes->removeItem(name);
            }
            if (const auto interfaces = env.getInterfaceRegistry()) {
                (void)interfaces->removeInterfacesIf(
                    [&](const std::string&, const auto& definition) { return isOwn(definition); });
            }
        }

        // MYT-719: a main-program class holds its parent weakly; unloading the
        // parent's library would leave it without inherited members.
        void requireNoMainSubclass(const std::string& libraryName, const environment::Environment& env)
        {
            const auto classRegistry = env.getClassRegistry();
            for (const auto& name : classRegistry->getAllItemNames()) {
                const auto classDef = classRegistry->findClass(name);
                const auto parent = classDef ? classDef->getParentClass() : nullptr;
                if (parent && classDef->getOrigin().library.empty() && parent->getOrigin().library == libraryName) {
                    throw std::runtime_error(
                        "Cannot unload library '" + libraryName + "': class '" + name +
                        "' extends its class '" + parent->getName() + "'");
                }
            }
        }
    }

    namespace
    {
        // What went wrong, and where, on one line.
        std::string describe(const std::exception& e)
        {
            const auto* error = dynamic_cast<const errors::ScriptException*>(&e);
            if (!error) return e.what();
            const auto* thrown = dynamic_cast<const errors::UserException*>(error);
            const std::string message = thrown
                ? thrown->getExceptionTypeName() + ": " + thrown->getDetail() : error->getMessage();
            const auto& location = error->getLocation();
            return location.getFilename() == "<unknown>" ? message : message + " (at " + location.toString() + ")";
        }
    }

    void TransitiveDependencyLoader::addSearchPath(const std::string& path)
    {
        pathResolver.addSearchPath(path);
    }

    namespace
    {
        // The library's code is running, or something the VM keeps will run
        // it later. Each of these ends by itself, or by a call the script can
        // make, and the library can be unloaded then.
        void requireNoCodeInUse(const std::string& libraryName, const vm::bytecode::BytecodeProgram* program,
                                const vm::runtime::VirtualMachine& vm)
        {
            const std::string refused = "Cannot unload library '" + libraryName + "': ";
            if (!program) return;
            if (vm.isInitializationUnfinished(*program)) {
                throw std::runtime_error(refused + "its static initializers have not finished");
            }
            if (vm.isProgramRunning(program)) {
                throw std::runtime_error(refused + "its code is running");
            }
            if (vm.isProgramSuspended(program)) {
                throw std::runtime_error(refused + "an async call into its code has not finished");
            }
            if (vm.getNativeCallbacks().anyInto(*program, libraryName)) {
                throw std::runtime_error(refused + "a server still has a callback of it (stop the server first)");
            }
        }
    }

    void TransitiveDependencyLoader::unloadLibrary(
        const std::string& libraryName,
        vm::runtime::VirtualMachine& vm,
        std::shared_ptr<environment::Environment> env)
    {
        const auto index = findOwned(libraryName);
        if (!index) {
            throw std::runtime_error(
                "Cannot unload library '" + libraryName + "': not loaded by this loader");
        }
        const std::string dependent = findDependent(libraryName, *env);
        if (!dependent.empty()) {
            throw std::runtime_error(
                "Cannot unload library '" + libraryName + "': library '" + dependent + "' depends on it");
        }

        const auto ptrIt = vmProgramPointers.find(libraryName);
        if (ptrIt != vmProgramPointers.end()) {
            requireNoCodeInUse(libraryName, ptrIt->second, vm);
        }

        // MYT-718: what other programs declare too stays. Before the check: a
        // class that stays may have subclasses. It does no harm if the unload
        // is refused, as the new owner is loaded too.
        SharedDefinitions::handOver(libraryName, vm.getProgram(), ownedPrograms, *env);
        requireNoMainSubclass(libraryName, *env);
        removeLibrary(*index, vm, env);
    }

    std::optional<size_t> TransitiveDependencyLoader::findOwned(const std::string& libraryName) const
    {
        for (size_t i = 0; i < ownedPrograms.size(); ++i) {
            if (ownedPrograms[i] && ownedPrograms[i]->metadata.name == libraryName) return i;
        }
        return std::nullopt;
    }

    std::string TransitiveDependencyLoader::findDependent(const std::string& libraryName,
                                                          const environment::Environment& env) const
    {
        for (const auto& prog : ownedPrograms) {
            if (!prog || prog->metadata.name == libraryName || !env.isLibraryLoaded(prog->metadata.name)) continue;
            for (const auto& dep : prog->dependencies) {
                if (dep.name == libraryName) return prog->metadata.name;
            }
        }
        return {};
    }

    void TransitiveDependencyLoader::discardLibrary(const std::string& libraryName,
                                                    vm::runtime::VirtualMachine& vm,
                                                    const std::shared_ptr<environment::Environment>& env)
    {
        // Its initializer may have loaded libraries that depend on it.
        for (std::string dependent = findDependent(libraryName, *env); !dependent.empty();
             dependent = findDependent(libraryName, *env)) {
            discardLibrary(dependent, vm, env);
        }
        const auto index = findOwned(libraryName);
        if (!index) return;  // one of its initializers unloaded it

        vm.abandonCallsInto(ownedPrograms[*index]->bytecodeProgram, libraryName);
        SharedDefinitions::handOver(libraryName, vm.getProgram(), ownedPrograms, *env);
        services::ParentRelinker::unlink(*env->getClassRegistry(), libraryName);
        removeLibrary(*index, vm, env);
    }

    void TransitiveDependencyLoader::discardLibraries(const std::vector<std::string>& loaded,
                                                      vm::runtime::VirtualMachine& vm,
                                                      const std::shared_ptr<environment::Environment>& env)
    {
        for (auto name = loaded.rbegin(); name != loaded.rend(); ++name) discardLibrary(*name, vm, env);
    }

    void TransitiveDependencyLoader::removeLibrary(size_t index, vm::runtime::VirtualMachine& vm,
                                                   const std::shared_ptr<environment::Environment>& env)
    {
        const MtcLibProgram& target = *ownedPrograms[index];
        const std::string libraryName = target.metadata.name;

        // MYT-556: a library exports everything its program holds, the stdlib
        // classes it bundled included; a class another program registered
        // first (the main program's Class, Object, ...) is not this
        // library's and stays.
        auto isOwn = [&](const auto& definition) {
            return definition && definition->getOrigin().library == libraryName;
        };
        // MYT-745: all are marked before the first is removed, as a class
        // takes hold of its parent then.
        for (const auto& exp : target.exports) {
            const auto classDef = exp.kind == SymbolKind::CLASS ? env->findClass(exp.name) : nullptr;
            if (isOwn(classDef)) classDef->markUnloaded();
        }
        for (const auto& exp : target.exports) {
            switch (exp.kind) {
                case SymbolKind::CLASS:
                    // MYT-540: through the Environment, so services (the
                    // reflection context) drop what they hold for the class.
                    if (const auto classDef = env->findClass(exp.name); isOwn(classDef)) {
                        // MYT-719: compiled code compares receivers with it.
                        vm.retainUntilIdle(classDef);
                        (void)env->removeClass(exp.name);
                    }
                    break;
                case SymbolKind::INTERFACE:
                    // MYT-544: as for classes, so reflection drops its mirrors.
                    if (isOwn(env->findInterface(exp.name))) (void)env->removeInterface(exp.name);
                    break;
                case SymbolKind::FUNCTION:  // SharedDefinitions::replaceFunctions
                    break;
                case SymbolKind::VARIABLE:
                    break;
            }
        }

        SharedDefinitions::replaceFunctions(libraryName, ownedPrograms, env);

        removeAliases(*env, libraryName);

        const auto ptrIt = vmProgramPointers.find(libraryName);
        // Remove bytecode program from VM using the exact pointer that was registered.
        if (ptrIt == vmProgramPointers.end() || !vm.removeLoadedProgram(ptrIt->second)) {
            throw std::runtime_error(
                "Cannot unload library '" + libraryName +
                "': failed to remove bytecode program from VM");
        }
        vmProgramPointers.erase(ptrIt);

        // Unmark from environment
        (void)env->unmarkLibraryLoaded(libraryName);

        // Release ownership: destroys the MtcLibProgram, now or once no
        // compiled code runs that can still name it (MYT-719).
        vm.retainUntilIdle(std::shared_ptr<const MtcLibProgram>(std::move(ownedPrograms[index])));
        ownedPrograms.erase(ownedPrograms.begin() + static_cast<std::ptrdiff_t>(index));
    }

    void TransitiveDependencyLoader::releaseAll(vm::runtime::VirtualMachine& vm, environment::Environment& env)
    {
        for (const auto& [name, program] : vmProgramPointers) {
            (void)vm.removeLoadedProgram(program);
            (void)env.unmarkLibraryLoaded(name);
        }
        vmProgramPointers.clear();
        ownedPrograms.clear();
    }

    void TransitiveDependencyLoader::loadLibraryWithDependencies(
        const std::string& path,
        vm::runtime::VirtualMachine& vm,
        std::shared_ptr<environment::Environment> env)
    {
        (void)loadWithDependencies(path, vm, env);
    }

    void TransitiveDependencyLoader::loadAndInitialize(
        const std::string& path,
        vm::runtime::VirtualMachine& vm,
        std::shared_ptr<environment::Environment> env)
    {
        const LoadResult result = loadWithDependencies(path, vm, env);
        std::string failure;
        try {
            std::unordered_set<std::string> visited;
            initializeLibrary(result.library, vm, visited);
            return;
        }
        catch (const std::exception& e) {
            failure = e.what();
        }
        // After the catch: the exception may be an object of the library.
        discardLibraries(result.loaded, vm, env);
        throw std::runtime_error(failure);
    }

    void TransitiveDependencyLoader::initializeLibrary(const std::string& libraryName,
                                                       vm::runtime::VirtualMachine& vm,
                                                       std::unordered_set<std::string>& visited) const
    {
        const auto index = findOwned(libraryName);
        if (!index || !visited.insert(libraryName).second) return;
        // Names, and a copy: an initializer may load libraries, or wait while
        // another task does.
        std::vector<std::string> dependencies;
        for (const auto& dependency : ownedPrograms[*index]->dependencies) dependencies.push_back(dependency.name);
        const auto& program = ownedPrograms[*index]->bytecodeProgram;
        for (const auto& dependency : dependencies) initializeLibrary(dependency, vm, visited);

        if (vm.isInitializationWaiting(program)) {
            throw std::runtime_error("library '" + libraryName +
                                     "' is not ready: another task loads it and waits in its static initializers");
        }
        try {
            vm.runStaticInitializers(program);
        }
        catch (const std::exception& e) {
            throw std::runtime_error("a static initializer of library '" + libraryName + "' failed: " + describe(e));
        }
    }

    TransitiveDependencyLoader::LoadResult TransitiveDependencyLoader::loadWithDependencies(
        const std::string& path,
        vm::runtime::VirtualMachine& vm,
        const std::shared_ptr<environment::Environment>& env)
    {
        MtcLibProgram lib = MtcLibSerializer::readFile(path);

        // Copy the name before moving — the reference would dangle after std::move
        const std::string libName = lib.metadata.name;
        if (env->isLibraryLoaded(libName)) {
            return {libName, {}};
        }

        // What it needs may stand beside it, or with the libraries of the
        // program (MYT-757).
        MtcPathResolver places = pathResolver;
        if (programFolders && !lib.dependencies.empty()) places.addFirstSearchPaths(programFolders());
        places.addFirstSearchPaths({std::filesystem::absolute(path).parent_path().string()});

        // Collect this library and all transitive dependencies
        std::unordered_map<std::string, MtcLibProgram> collected;
        collected[libName] = std::move(lib);

        for (const auto& dep : collected[libName].dependencies) {
            collectDependencies(places, dep.name, dep.versionConstraint, collected, env);
        }

        // Load everything in topological order
        LoadResult result{libName, loadInOrder(collected, vm, env)};
        warnOfRebuilt(result.loaded);
        return result;
    }

    void TransitiveDependencyLoader::warnOfRebuilt(const std::vector<std::string>& loaded) const
    {
        for (const auto& name : loaded) {
            for (const auto& used : ownedPrograms[*findOwned(name)]->bytecodeProgram.getLibraries()) {
                const auto dependency = findOwned(used.name);
                const std::string note = !dependency ? std::string() :
                    ProgramLibraries::changedSince(used, *ownedPrograms[*dependency], "library '" + name + "'");
                if (!note.empty()) std::cerr << "[mType] Warning: " << note << "\n";
            }
        }
    }

    void TransitiveDependencyLoader::loadLibrariesWithDependencies(
        const std::vector<std::string>& paths,
        vm::runtime::VirtualMachine& vm,
        std::shared_ptr<environment::Environment> env)
    {
        std::unordered_map<std::string, MtcLibProgram> collected;

        // Deserialize each root library and collect its transitive dependencies
        for (const auto& path : paths) {
            MtcLibProgram lib = MtcLibSerializer::readFile(path);

            const std::string libName = lib.metadata.name;
            if (env->isLibraryLoaded(libName) || collected.count(libName)) {
                continue;
            }

            collected[libName] = std::move(lib);

            for (const auto& dep : collected[libName].dependencies) {
                collectDependencies(pathResolver, dep.name, dep.versionConstraint, collected, env);
            }
        }

        if (!collected.empty()) {
            warnOfRebuilt(loadInOrder(collected, vm, env));
        }
    }

    void TransitiveDependencyLoader::loadPrograms(std::vector<MtcLibProgram> libraries,
                                                  vm::runtime::VirtualMachine& vm,
                                                  const std::shared_ptr<environment::Environment>& env)
    {
        std::unordered_map<std::string, MtcLibProgram> collected;
        for (auto& library : libraries) {
            const std::string name = library.metadata.name;
            if (env->isLibraryLoaded(name)) {
                requireLoadedVersion(library.metadata);
            } else {
                collected.emplace(name, std::move(library));
            }
        }
        if (!collected.empty()) (void)loadInOrder(collected, vm, env);
    }

    void TransitiveDependencyLoader::requireLoadedVersion(const MtcLibMetadata& needed) const
    {
        const auto owned = findOwned(needed.name);
        if (!owned) return;
        const auto& loaded = ownedPrograms[*owned]->metadata;
        if (loaded.version != needed.version) {
            throw std::runtime_error("The program needs library '" + needed.name + "' " + needed.version + ", but " +
                                     loaded.version + " is loaded");
        }
        if (loaded.sourceHash != needed.sourceHash) {
            std::cerr << "[mType] Warning: library '" << needed.name
                      << "' was built again since it was loaded: the program runs with the loaded one\n";
        }
    }

    namespace
    {
        MtcLibProgram readDependency(const MtcPathResolver& places, const std::string& libraryName,
                                     const std::string& versionConstraint)
        {
            std::string others;
            for (const auto& path : places.filesFor(libraryName, versionConstraint)) {
                try {
                    MtcLibProgram library = MtcLibSerializer::readFile(path);
                    const auto& found = library.metadata;
                    // The best file counts as it is. One that stands in for a
                    // damaged one has to be what was asked for.
                    if (others.empty() || (found.name == libraryName &&
                                           DependencyResolver::satisfies(found.version, versionConstraint))) return library;
                    others += "\n  Library file " + path + " has '" + found.name + "' " + found.version;
                }
                catch (const std::exception& e) {
                    others += std::string("\n  ") + e.what();
                }
            }
            throw std::runtime_error(
                "Transitive dependency '" + libraryName + "' not found. Searched: " + places.describePlaces(libraryName) +
                others);
        }
    }

    void TransitiveDependencyLoader::collectDependencies(
        const MtcPathResolver& places,
        const std::string& libraryName,
        const std::string& versionConstraint,
        std::unordered_map<std::string, MtcLibProgram>& collected,
        std::shared_ptr<environment::Environment> env)
    {
        // Skip if already collected or already loaded in the environment
        if (collected.count(libraryName) || env->isLibraryLoaded(libraryName)) {
            return;
        }

        // Store before recursing (prevents cycles, mirrors LibraryLinker pattern)
        collected[libraryName] = readDependency(places, libraryName, versionConstraint);

        // Recurse into transitive dependencies
        for (const auto& dep : collected[libraryName].dependencies) {
            collectDependencies(places, dep.name, dep.versionConstraint, collected, env);
        }
    }

    std::vector<std::string> TransitiveDependencyLoader::loadInOrder(
        std::unordered_map<std::string, MtcLibProgram>& collected,
        vm::runtime::VirtualMachine& vm,
        std::shared_ptr<environment::Environment> env)
    {
        // Resolve topological order (detects cycles and version conflicts)
        auto resolution = dependencyResolver.resolve(collected);
        if (!resolution.success) {
            throw std::runtime_error(
                "Library dependency resolution failed: " + resolution.errorMessage);
        }

        // Load each library in topological order.
        // Move programs into ownedPrograms to keep BytecodeProgram pointers alive —
        // the VM stores raw pointers via addLoadedProgram().
        std::vector<std::string> loaded;
        try {
            for (const auto& name : resolution.loadOrder) {
                const auto it = collected.find(name);
                if (it == collected.end()) continue;
                auto owned = std::make_unique<MtcLibProgram>(std::move(it->second));
                // Capture the pointer BEFORE loadLibrary, since that's what addLoadedProgram stores
                const vm::bytecode::BytecodeProgram* progPtr = &owned->bytecodeProgram;
                libraryLoader.loadLibrary(*owned, vm, env);
                loaded.push_back(owned->metadata.name);
                vmProgramPointers[owned->metadata.name] = progPtr;
                ownedPrograms.push_back(std::move(owned));
            }
            if (onLoaded) onLoaded(env);
        }
        catch (...) {
            // All or nothing: a dependency would stay loaded on its own.
            discardLibraries(loaded, vm, env);
            throw;
        }
        return loaded;
    }
}
