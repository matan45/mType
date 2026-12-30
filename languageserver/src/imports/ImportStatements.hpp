#pragma once

#include "../../../mType/token/Token.hpp"

#include <cstddef>
#include <string>
#include <vector>

namespace mtype::lsp::imports
{
    // MYT-441 / MYT-442 — the import statements of a document, read from its
    // tokens with the engine's grammar (StatementParser::parseImport):
    //   import { A, B as C } from "path";      selective (a trailing comma is allowed)
    //   import * from "path";                  wildcard
    //   import lib "Name";                     library
    //   import lib { A as B } from "Name";     library, selective
    // Statements may span lines. Offsets are byte offsets into the content.

    enum class ImportKind { Selective, Wildcard, Library, LibrarySelective };

    struct ImportName
    {
        std::string name;
        std::string alias;  // "" without `as`
    };

    struct ImportStatement
    {
        ImportKind kind = ImportKind::Selective;
        std::string path;               // between the quotes, exactly as written
        std::vector<ImportName> names;  // the selective forms' list
        std::size_t start = 0;          // the `import` keyword
        std::size_t end = 0;            // just past the `;`
        std::size_t lastNameEnd = 0;    // just past the last listed name (or its alias)
        std::size_t firstToken = 0;     // token index of `import`
        std::size_t pathToken = 0;      // token index of the path
        std::size_t lastToken = 0;      // token index of `;`
        bool commentInside = false;     // a comment between `import` and `;`
        std::string trailingComment;    // a comment after the `;` on the same line, as written
        bool codeAfter = false;         // other code after the `;` on the same line

        bool isLibrary() const { return kind == ImportKind::Library || kind == ImportKind::LibrarySelective; }
        bool isSelective() const { return kind == ImportKind::Selective || kind == ImportKind::LibrarySelective; }
    };

    // Every well-formed import statement, in source order, late ones (after
    // other code) included. A malformed one is skipped.
    std::vector<ImportStatement> scanImports(const std::vector<token::Token>& tokens, const std::string& content);

    // A file that an import statement names.
    struct ImportedPath
    {
        std::string path;       // between the quotes, exactly as written
        std::size_t token = 0;  // its index in `tokens`
    };

    // The files that the document imports; a statement whose `;` is still
    // missing counts.
    std::vector<ImportedPath> scanImportedPaths(const std::vector<token::Token>& tokens, const std::string& content);

    // The same for a text alone, for a search over many files. An import in a
    // comment counts too.
    std::vector<std::string> importedPathsIn(const std::string& content);
}
