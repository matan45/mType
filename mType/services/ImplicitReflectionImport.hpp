#pragma once

namespace ast
{
    class ASTNode;
}

namespace environment
{
    class Environment;
}

namespace services
{
    class ImportManager;

    /**
     * @brief MYT-718: getClass() without an import of lib/reflect
     *
     * getClass() is built in, but the Class it returns lives in the standard
     * library. When a program (its root or any file it imports) calls
     * getClass() and nothing provides that class, the root program gets one
     * more import, of the reflect/Class.mt of the first library found
     * (util::StandardLibrarySearch). From there on it is an ordinary import:
     * it is compiled into the .mtc, .mtcLib or executable, which then runs
     * without the library.
     *
     * Also reports a @Proxyable interface without lib/reflect's Proxy.mt.
     *
     * Runs once the program's imports are resolved and before the optimizer
     * and the compiler. A program with no getClass() call is not changed, and
     * no library is looked for.
     */
    class ImplicitReflectionImport
    {
    public:
        /// @throws errors::TypeException when no library is found, when a type
        ///         of the program has the name of a reflection class, or when
        ///         the program mixes two copies of the library, or when a
        ///         proxy class is generated without reflect/Proxy.mt
        static void apply(ast::ASTNode* root, ImportManager& imports, const environment::Environment& environment);
    };
}
