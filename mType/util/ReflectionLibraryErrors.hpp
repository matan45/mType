#pragma once

#include "StandardLibraryRoots.hpp"

#include <optional>
#include <string>
#include <vector>

// MYT-718: what can go wrong when getClass() brings in lib/reflect, and the
// messages. Shared by the compiler and the language server.
namespace util
{
    // A class or interface declaration.
    struct DeclaredType
    {
        std::string name;
        std::string file;
        int line = 0;
        int column = 0;
        bool isInterface = false;
        std::string shape;  // an interface's ast::utils::InterfaceShape
    };

    // One name declared by the program and by the reflection library's files.
    struct LibraryNameClash
    {
        DeclaredType program;
        DeclaredType library;
        bool twoLibraries = false;  // the program's is the same file of another library copy

        /// `callSite` is the getClass() call, as "file:line".
        std::string message(const std::string& callSite) const;
    };

    /// The first clash. One caused by two library copies is found before a
    /// class of the user's own, because its fix (one library) is another.
    std::optional<LibraryNameClash> findLibraryClash(const std::vector<DeclaredType>& program,
                                                     const std::vector<DeclaredType>& library);

    // getClass() was called and no library was found.
    struct MissingReflectionLibrary
    {
        std::string message;
        std::string importFile;  // the Class.mt an import would name, if one was found nearby
    };

    MissingReflectionLibrary missingReflectionLibrary(const StandardLibrarySearch& search,
                                                      const std::string& callFile);

    /// The same for reflect/Proxy.mt, which the class generated for a
    /// @Proxyable interface in `file` uses.
    MissingReflectionLibrary missingProxyLibrary(const StandardLibrarySearch& search, const std::string& file);
}
