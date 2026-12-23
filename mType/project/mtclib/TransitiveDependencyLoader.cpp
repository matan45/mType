#include "TransitiveDependencyLoader.hpp"
#include "../../environment/registry/ClassDefinition.hpp"
#include "../../environment/registry/ClassRegistry.hpp"
#include "../../environment/registry/InterfaceDefinition.hpp"
#include "../../environment/registry/InterfaceRegistry.hpp"
#include <cstddef>
#include "MtcLibSerializer.hpp"
#include "SharedDefinitions.hpp"
#include <fstream>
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

    TransitiveDependencyLoader::TransitiveDependencyLoader(const std::string& projectRoot)
        : pathResolver(projectRoot)
    {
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
        // Find the owned program by name
        MtcLibProgram* targetLib = nullptr;
        size_t targetIndex = 0;
        for (size_t i = 0; i < ownedPrograms.size(); ++i) {
            if (ownedPrograms[i] && ownedPrograms[i]->metadata.name == libraryName) {
                targetLib = ownedPrograms[i].get();
                targetIndex = i;
                break;
            }
        }

        if (!targetLib) {
            throw std::runtime_error(
                "Cannot unload library '" + libraryName + "': not loaded by this loader");
        }

        // Check if any other loaded library depends on this one
        for (const auto& prog : ownedPrograms) {
            if (!prog || prog->metadata.name == libraryName) continue;
            if (!env->isLibraryLoaded(prog->metadata.name)) continue;

            for (const auto& dep : prog->dependencies) {
                if (dep.name == libraryName) {
                    throw std::runtime_error(
                        "Cannot unload library '" + libraryName +
                        "': library '" + prog->metadata.name + "' depends on it");
                }
            }
        }

        auto ptrIt = vmProgramPointers.find(libraryName);
        if (ptrIt != vmProgramPointers.end()) {
            requireNoCodeInUse(libraryName, ptrIt->second, vm);
        }

        // MYT-718: what other programs declare too stays. Before the check: a
        // class that stays may have subclasses. It does no harm if the unload
        // is refused, as the new owner is loaded too.
        SharedDefinitions::handOver(libraryName, vm.getProgram(), ownedPrograms, *env);
        requireNoMainSubclass(libraryName, *env);

        // Remove exported symbols from registries

        // MYT-556: a library exports everything its program holds, the stdlib
        // classes it bundled included; a class another program registered
        // first (the main program's Class, Object, ...) is not this
        // library's and stays.
        auto isOwn = [&](const auto& definition) {
            return definition && definition->getOrigin().library == libraryName;
        };
        for (const auto& exp : targetLib->exports) {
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
        vm.retainUntilIdle(std::shared_ptr<const MtcLibProgram>(std::move(ownedPrograms[targetIndex])));
        ownedPrograms.erase(ownedPrograms.begin() + static_cast<std::ptrdiff_t>(targetIndex));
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
        // Deserialize the root library from the given path
        std::ifstream inFile(path, std::ios::binary);
        if (!inFile) {
            throw std::runtime_error("Could not open library file: " + path);
        }

        MtcLibProgram lib = MtcLibSerializer::deserialize(inFile);
        inFile.close();

        // Copy the name before moving — the reference would dangle after std::move
        const std::string libName = lib.metadata.name;
        if (env->isLibraryLoaded(libName)) {
            return;
        }

        // Collect this library and all transitive dependencies
        std::unordered_map<std::string, MtcLibProgram> collected;
        collected[libName] = std::move(lib);

        for (const auto& dep : collected[libName].dependencies) {
            collectDependencies(dep.name, dep.versionConstraint, collected, env);
        }

        // Load everything in topological order
        loadInOrder(collected, vm, env);
    }

    void TransitiveDependencyLoader::loadLibrariesWithDependencies(
        const std::vector<std::string>& paths,
        vm::runtime::VirtualMachine& vm,
        std::shared_ptr<environment::Environment> env)
    {
        std::unordered_map<std::string, MtcLibProgram> collected;

        // Deserialize each root library and collect its transitive dependencies
        for (const auto& path : paths) {
            std::ifstream inFile(path, std::ios::binary);
            if (!inFile) {
                throw std::runtime_error("Could not open library file: " + path);
            }

            MtcLibProgram lib = MtcLibSerializer::deserialize(inFile);
            inFile.close();

            const std::string libName = lib.metadata.name;
            if (env->isLibraryLoaded(libName) || collected.count(libName)) {
                continue;
            }

            collected[libName] = std::move(lib);

            for (const auto& dep : collected[libName].dependencies) {
                collectDependencies(dep.name, dep.versionConstraint, collected, env);
            }
        }

        if (!collected.empty()) {
            loadInOrder(collected, vm, env);
        }
    }

    void TransitiveDependencyLoader::collectDependencies(
        const std::string& libraryName,
        const std::string& versionConstraint,
        std::unordered_map<std::string, MtcLibProgram>& collected,
        std::shared_ptr<environment::Environment> env)
    {
        // Skip if already collected or already loaded in the environment
        if (collected.count(libraryName) || env->isLibraryLoaded(libraryName)) {
            return;
        }

        // Resolve path via MtcPathResolver
        auto libPath = versionConstraint.empty()
            ? pathResolver.resolve(libraryName)
            : pathResolver.resolve(libraryName, versionConstraint);

        if (!libPath) {
            std::string searchedPaths;
            for (const auto& sp : pathResolver.getSearchPaths()) {
                if (!searchedPaths.empty()) searchedPaths += ", ";
                searchedPaths += "'" + sp + "'";
            }
            throw std::runtime_error(
                "Transitive dependency '" + libraryName + "' not found. Searched: " + searchedPaths);
        }

        // Deserialize
        std::ifstream inFile(*libPath, std::ios::binary);
        if (!inFile) {
            throw std::runtime_error("Could not open library file: " + *libPath);
        }

        MtcLibProgram lib = MtcLibSerializer::deserialize(inFile);
        inFile.close();

        // Store before recursing (prevents cycles, mirrors LibraryLinker pattern)
        collected[libraryName] = std::move(lib);

        // Recurse into transitive dependencies
        for (const auto& dep : collected[libraryName].dependencies) {
            collectDependencies(dep.name, dep.versionConstraint, collected, env);
        }
    }

    void TransitiveDependencyLoader::loadInOrder(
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
        for (const auto& name : resolution.loadOrder) {
            auto it = collected.find(name);
            if (it != collected.end()) {
                auto owned = std::make_unique<MtcLibProgram>(std::move(it->second));
                // Capture the pointer BEFORE loadLibrary, since that's what addLoadedProgram stores
                const vm::bytecode::BytecodeProgram* progPtr = &owned->bytecodeProgram;
                libraryLoader.loadLibrary(*owned, vm, env);
                vmProgramPointers[owned->metadata.name] = progPtr;
                ownedPrograms.push_back(std::move(owned));
            }
        }
        if (onLoaded) onLoaded(env);
    }
}
