#pragma once

#include "DeclarationNodes.hpp"

#include <cstddef>
#include <string>
#include <vector>

// Like DeclarationNodes.hpp only for src/handlers.
namespace mtype::lsp::callhier {

// MYT-756 — what a name in the text means when it is that of a variable or a
// field. Names of types, functions and methods are no NameUse, except where
// they stand alone (Unbound).
struct NameUse {
    enum class Kind {
        Variable,  // a local, a parameter or a script variable of the document
        Field,
        Unbound    // the document declares no such variable: an imported file may
    };

    std::size_t token = 0;  // its index in Document::tokens
    Kind kind = Kind::Unbound;
    bool isDeclaration = false;
    bool isScriptVariable = false;                // a variable of the top-level code
    const ::ast::ASTNode* declaration = nullptr;  // of a variable: the node that declares it
    std::string owner;                            // of a field: its class, "" when the receiver's type is not known

    // By its first assignment, `x = 1;`.
    bool isDeclaredWithoutType() const;
};

// The uses of `name` in `doc`, each token once, in no order. An assignment
// without a type declares a local unless the variable exists: `isImported`
// says that a file which `doc` imports has a script variable of that name.
std::vector<NameUse> usesOf(const Document& doc, const std::string& name, bool isImported = false);

// The one whose name is at `pos`, null for none.
const NameUse* useAt(const Document& doc, const std::vector<NameUse>& uses, const Position& pos);

// Whether both are the same variable or field; both of one document, or fields.
bool meansTheSame(const NameUse& a, const NameUse& b);

} // namespace mtype::lsp::callhier
