#pragma once

#include "NameMeanings.hpp"

#include <cstddef>
#include <optional>
#include <string>

namespace mtype::lsp { struct Document; class ProgramNames; }

namespace mtype::lsp {

// MYT-756 — what a rename changes: one declaration, or a method with those
// that it overrides, implements or is overridden by.
struct RenameTarget {
    enum class Kind {
        TopLevel,        // a class, interface or function
        Field,
        Method,
        ScriptVariable,  // a variable of the top-level code: importing files see it
        Local,           // this kind and the next two are names of one document
        TypeParameter,
        Alias            // of an import
    };

    std::string name;
    Kind kind = Kind::Local;
    std::string file;          // canonical path of the file that declares it
    std::string type;          // that declares the field or method
    std::size_t scope = 0;     // of a type parameter: the token that declares it
    callhier::NameUse use{};   // of a local variable
    bool isAccessor = false;   // the method that @Getter or @Setter generates, renamed with its field

    bool isOfOneDocument() const {
        return kind == Kind::Local || kind == Kind::TypeParameter || kind == Kind::Alias;
    }
    bool isMember() const { return kind == Kind::Field || kind == Kind::Method; }
};

// What the identifier `token` of `doc` names. Nothing, with `error` for the
// user, when that has no declaration, or can't be renamed on its own.
std::optional<RenameTarget> renameTargetAt(ProgramNames& names, const Document& doc, std::size_t token,
                                           std::string& error);

} // namespace mtype::lsp
