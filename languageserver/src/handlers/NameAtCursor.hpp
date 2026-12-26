#pragma once

#include "NameUses.hpp"

#include <optional>
#include <string>
#include <vector>

// Like DeclarationNodes.hpp only for src/handlers.
namespace mtype::lsp::callhier {

// Whether the top-level code of `doc` declares the variable `name`.
bool declaresScriptVariable(const Document& doc, const std::string& name);

// The file that declares the script variable `name` among those that `doc`
// imports, "" for none.
std::string importedVariableFile(DocumentManager& documents, const Document& doc, const std::string& name);

// The uses in `doc` of the script variable `name` that `file` declares. None
// unless `doc` is that file or imports it.
std::vector<NameUse> usesOfScriptVariable(const Document& doc, const std::string& name, const std::string& file);

// The class whose field `name` a constructor parameter fills because it has
// its name: `constructor(int k) {}` sets `this.k`. "" for any other `use`,
// and when the body says so itself, with `this.k = k;`.
std::string classFilledByName(const Document& doc, const NameUse& use, const std::string& name);

// MYT-756 — the variable or field at the cursor, for Find References and rename.
struct NameAtCursor {
    std::string name;
    NameUse use;
    std::vector<NameUse> uses;       // of the name in the cursor's document, whatever they mean
    std::string scriptVariableFile;  // that declares it, "" when it is no script variable
};

// `name` is the word at `pos`. Nothing for the name of a type, function or
// method, and for a document whose AST is that of an earlier text.
std::optional<NameAtCursor> nameAtCursor(DocumentManager& documents, const Document& doc, const std::string& name,
                                         const Position& pos);

} // namespace mtype::lsp::callhier
