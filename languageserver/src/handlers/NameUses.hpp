#pragma once

#include "DeclarationNodes.hpp"

#include <cstddef>
#include <memory>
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
        BuiltIn,   // a member that no class declares: `length` of an array
        Unbound    // the document declares no such variable: an imported file may
    };

    std::size_t token = 0;  // its index in Document::tokens
    Kind kind = Kind::Unbound;
    bool isDeclaration = false;
    bool isScriptVariable = false;                // a variable of the top-level code
    const ::ast::ASTNode* declaration = nullptr;  // of a variable: the node that declares it
    std::string owner;                            // of a field: its class, "" when the receiver's type is not known
    bool isUntyped = false;                       // a variable declared by its first assignment, `x = 1;`
};

// The uses of `name` in `doc`, each token once, in no order. An assignment
// without a type declares a local unless the variable exists: `isImported`
// says that a file which `doc` imports has a script variable of that name.
// `environment` stands in for the document's own, for a document seen as a
// part of a larger program.
std::vector<NameUse> usesOf(const Document& doc, const std::string& name, bool isImported = false,
                            const std::shared_ptr<environment::Environment>& environment = nullptr);

// The one whose name is at `pos`, null for none.
const NameUse* useAt(const Document& doc, const std::vector<NameUse>& uses, const Position& pos);

// Whether a type is none of a class or interface: an array or a primitive.
bool isBuiltIn(const std::string& type);

// Whether both are the same variable or field; both of one document, or fields.
bool meansTheSame(const NameUse& a, const NameUse& b);

} // namespace mtype::lsp::callhier
