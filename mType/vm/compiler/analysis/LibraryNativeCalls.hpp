#pragma once
#include <set>
#include <string>

namespace ast { class ASTNode; }
namespace environment { class Environment; }

namespace vm::compiler::analysis
{
    /**
     * A program may declare a function with the name of a builtin native. Its
     * own files then call that function, but the standard library source it
     * imports was written against the native (`indexOf` in String.mt) and keeps
     * calling it: those calls get the native's reserved name
     * (constants::call::BUILTIN_PREFIX), which no function can have.
     */
    class LibraryNativeCalls
    {
    public:
        // Renames the calls in the closure of `root`. Returns the reserved
        // names in order, none when the program declares no such function.
        static std::set<std::string> keep(ast::ASTNode* root, const environment::Environment& environment);
    };
}
