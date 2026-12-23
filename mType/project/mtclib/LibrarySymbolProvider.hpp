#pragma once
#include "MtcLibFormat.hpp"
#include "../../environment/Environment.hpp"
#include <memory>
#include <string>
#include <vector>
#include <unordered_set>

namespace project::mtclib
{
    /**
     * Creates compile-time type stubs from library metadata.
     * Registers ClassDefinition, InterfaceDefinition, and FunctionDefinition
     * objects into the environment for type checking, without loading bytecode.
     */
    class LibrarySymbolProvider
    {
    public:
        // Register all public symbols from a library into the environment
        static void registerLibrarySymbols(
            const MtcLibProgram& library,
            std::shared_ptr<environment::Environment> environment);

        // Register only selected symbols from a library (for selective import)
        // Register only selected symbols from a library (for selective import)
        // If selectedSymbols is empty, registers all symbols (same as above)
        static void registerLibrarySymbols(
            const MtcLibProgram& library,
            std::shared_ptr<environment::Environment> environment,
            const std::vector<std::string>& selectedSymbols);

        // Register with aliases: import lib {Vector2 as Vec2} from "lib"
        // aliases maps original name -> alias name.
        // MYT-663: an alias is a second name. The definition is registered
        // under its own name too, which it reports (getName) and which the
        // library's bytecode uses. When that name is already taken by a
        // definition of the same library, the alias names that one; when it
        // is another library's, the new definition has its alias only.
        // MYT-718: throws, before anything is registered, when a name (its
        // alias, if it has one) is a type of the other kind, or a type the
        // program or another library declares differently
        // (TypeDeclarationClash).
        static void registerLibrarySymbols(
            const MtcLibProgram& library,
            std::shared_ptr<environment::Environment> environment,
            const std::vector<std::string>& selectedSymbols,
            const std::unordered_map<std::string, std::string>& aliases);

        // MYT-645: the same for a bare program (a loaded library's), so the
        // caller does not copy it into an MtcLibProgram first. The overloads
        // above forward here. MYT-556: `libraryName` is the library the
        // registered classes and interfaces come from (their DefinitionOrigin;
        // what unload removes); empty registers them as the main program's.
        static void registerLibrarySymbols(
            const vm::bytecode::BytecodeProgram& program,
            std::shared_ptr<environment::Environment> environment,
            const std::vector<std::string>& selectedSymbols = {},
            const std::unordered_map<std::string, std::string>& aliases = {},
            const std::string& libraryName = {});

        // The name `name` is imported as, "" when it has no alias.
        static std::string aliasOf(const std::unordered_map<std::string, std::string>& aliases,
                                   const std::string& name);

        // Registers the library's functions whose names are free.
        static void registerFunctionStubs(
            const vm::bytecode::BytecodeProgram& program,
            std::shared_ptr<environment::Environment> environment,
            const std::unordered_set<std::string>& filter,
            const std::unordered_map<std::string, std::string>& aliases,
            const std::string& libraryName);

    private:
        static void registerClassStubs(
            const vm::bytecode::BytecodeProgram& program,
            std::shared_ptr<environment::Environment> environment,
            const std::unordered_set<std::string>& filter,
            const std::unordered_map<std::string, std::string>& aliases,
            const std::string& libraryName);

        static void registerInterfaceStubs(
            const vm::bytecode::BytecodeProgram& program,
            std::shared_ptr<environment::Environment> environment,
            const std::unordered_set<std::string>& filter,
            const std::unordered_map<std::string, std::string>& aliases,
            const std::string& libraryName);
    };
}
