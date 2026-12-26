#pragma once

#include "NameUses.hpp"

#include <cstddef>
#include <memory>
#include <string>
#include <vector>

// Like DeclarationNodes.hpp only for src/handlers.
namespace mtype::lsp::callhier {

// One place in a document with a name, and what the name means there.
struct NameMeaning {
    enum class Kind {
        Local,           // a local variable or a parameter: `use` tells which one
        ScriptVariable,  // that the document declares
        Imported,        // a variable that the document does not declare
        Field,           // of `type`
        Method,          // of `type`
        TopLevel,        // a class, interface or function
        Listed,          // in `import { name }`: a type, function or script variable
        Alias,           // `import { Other as name }`, and its uses
        TypeParameter,   // the one that the token `scope` declares
        Annotation,      // an annotation, or a value of one
        BuiltIn,         // a member of an array or of a primitive
        Unknown          // the environment lacks a type to tell
    };

    std::size_t token = 0;  // index in Document::tokens
    Kind kind = Kind::Unknown;
    std::string type;       // the class or interface: the declaring one, or one that inherits the member
    std::size_t scope = 0;
    NameUse use{};
};

// MYT-756 — what `name` means at every place of the document's text where it
// stands, in the order of the text. For a document whose text parsed.
// `isImported` and `environment` as for usesOf.
std::vector<NameMeaning> meaningsOf(const Document& doc, const std::string& name, bool isImported = false,
                                    const std::shared_ptr<environment::Environment>& environment = nullptr);

} // namespace mtype::lsp::callhier
