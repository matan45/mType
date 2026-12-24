#pragma once
#include <string>
#include <string_view>
#include <unordered_map>
#include "../errors/SourceLocation.hpp"

namespace parser
{
    /// How a parser reads the names a file imports under an alias
    /// (`import { Int as Number } from ...`).
    enum class ImportAliasMode
    {
        Resolve,  ///< The AST names the imported symbol (the engine).
        AsWritten ///< The AST keeps the alias (the language server).
    };

    /// The aliases of one source file. An alias is a name of its file only:
    /// it is replaced while parsing, so no type name in the AST, and so in
    /// the bytecode, is an alias.
    class ImportAliases
    {
    public:
        explicit ImportAliases(ImportAliasMode mode) : mode(mode) {}

        /// An import of `symbol` under `name` (the symbol's own name when it
        /// has no alias); `library` is empty for an import from a file. Throws
        /// when `name` already stands for another symbol, or when `symbol`
        /// was imported from another library: a program holds one class of a name.
        void add(const std::string& name, const std::string& symbol, const std::string& library,
                 const errors::SourceLocation& location);

        /// Whether no symbol was imported by name.
        [[nodiscard]] bool empty() const noexcept { return symbolOf.empty(); }

        /// The imported symbol `name` is an alias of, or `name` itself.
        [[nodiscard]] std::string resolve(std::string_view name) const;

        /// Throws when a declaration of this file takes the name of an alias.
        void requireNotAlias(const std::string& declaredName, const errors::SourceLocation& location) const;

    private:
        ImportAliasMode mode;
        std::unordered_map<std::string, std::string> symbolOf;  // imported name -> symbol
        std::unordered_map<std::string, std::string> libraryOf; // symbol -> library
    };
}
