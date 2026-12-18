#include "LibraryLoader.hpp"
#include <cstddef>
#include "../../project/mtclib/MtcLibSerializer.hpp"
#include "../../project/mtclib/LibrarySymbolProvider.hpp"
#include <fstream>
#include <stdexcept>
#include <cstring>

namespace vm::runtime
{
    size_t LibraryLoader::loadLibrary(const std::string& path,
                                      VirtualMachine& vm,
                                      std::shared_ptr<environment::Environment> env)
    {
        std::ifstream inFile(path, std::ios::binary);
        if (!inFile) {
            throw std::runtime_error("Could not open library file: " + path);
        }

        auto lib = std::make_unique<project::mtclib::MtcLibProgram>(
            project::mtclib::MtcLibSerializer::deserialize(inFile));
        inFile.close();

        // Check if already loaded
        const std::string& libName = lib->metadata.name;
        if (env->isLibraryLoaded(libName)) {
            return vm.getLoadedProgramCount();
        }

        // Register symbols
        registerSymbolsFromLibrary(lib->bytecodeProgram, env, libName);

        // Add to VM's loaded programs
        vm.addLoadedProgram(&lib->bytecodeProgram);
        size_t programIndex = vm.getLoadedProgramCount() - 1;

        // Mark as loaded
        env->markLibraryLoaded(libName);

        // Transfer ownership
        loadedLibraries.push_back(std::move(lib));

        return programIndex;
    }

    size_t LibraryLoader::loadLibrary(project::mtclib::MtcLibProgram& lib,
                                      VirtualMachine& vm,
                                      std::shared_ptr<environment::Environment> env)
    {
        const std::string& libName = lib.metadata.name;
        if (env->isLibraryLoaded(libName)) {
            return vm.getLoadedProgramCount();
        }

        // Register symbols
        registerSymbolsFromLibrary(lib.bytecodeProgram, env, libName);

        // Add to VM's loaded programs
        vm.addLoadedProgram(&lib.bytecodeProgram);
        size_t programIndex = vm.getLoadedProgramCount() - 1;

        // Mark as loaded
        env->markLibraryLoaded(libName);

        return programIndex;
    }

    void LibraryLoader::releaseAll(VirtualMachine& vm, environment::Environment& env)
    {
        for (const auto& lib : loadedLibraries)
        {
            (void)vm.removeLoadedProgram(&lib->bytecodeProgram);
            (void)env.unmarkLibraryLoaded(lib->metadata.name);
        }
        loadedLibraries.clear();
    }

    void LibraryLoader::registerSymbolsFromLibrary(
        const vm::bytecode::BytecodeProgram& program,
        std::shared_ptr<environment::Environment> env,
        const std::string& libraryName)
    {
        // MYT-645: straight from the program. This used to copy the whole
        // program into an MtcLibProgram wrapper on every library load.
        project::mtclib::LibrarySymbolProvider::registerLibrarySymbols(program, env, {}, {}, libraryName);
    }
}
