#pragma once

#include <cstdint>
#include <string>

namespace runtimeTypes::klass
{
    /**
     * @brief MYT-556: where a class or interface definition came from
     *
     * `library` is the name of the loaded .mtcLib that registered the
     * definition (the name Library.unload takes); empty for the main program:
     * everything compiled from source or loaded from a .mtc, the stdlib
     * classes the program imports, Object and host classes.
     *
     * `sourceFile` is the file that declares it: the class name's location
     * when compiled from source; for a .mtc or .mtcLib, the debug location of
     * a class's first code (no format records its file, MYT-58), and what the
     * metadata of an interface says; empty when unknown. Paths use '/'
     * separators.
     *
     * `shape` is the declaration's vm::bytecode::DeclarationShape (MYT-718),
     * by which TypeDeclarationClash knows a second declaration of the name; 0
     * for a type no bytecode declares (Object, a host's).
     *
     * `code` is the fingerprint of a class's source (MYT-737), by which
     * TypeDeclarationClash knows another version of a class with the same
     * declaration; 0 when unknown (an interface, a generated class).
     */
    struct DefinitionOrigin
    {
        std::string library;
        std::string sourceFile;
        uint64_t shape = 0;
        uint64_t code = 0;

        /// A recorded file name as a source file: '\\' to '/', the parser's
        /// "<unknown>" placeholder to empty.
        static std::string normalizePath(const std::string& path)
        {
            if (path.empty() || path == "<unknown>")
            {
                return std::string();
            }
            std::string normalized = path;
            for (char& c : normalized)
            {
                if (c == '\\') c = '/';
            }
            return normalized;
        }
    };
}
