#include "RenameTarget.hpp"

#include "NameAtCursor.hpp"
#include "ProgramNames.hpp"
#include "../DocumentManager.hpp"
#include "../utils/LSPUtils.hpp"

#include <algorithm>
#include <utility>
#include <vector>

namespace mtype::lsp {

namespace {

using analysis::TypeMemberKind;
using callhier::NameMeaning;
using Kind = RenameTarget::Kind;

// Finds the declaration in the programs with the document. The files with the
// name have been loaded: those that the document imports, at least.
class Finder {
public:
    Finder(ProgramNames& names, const Document& doc, const std::string& name)
        : names_(names), doc_(doc), name_(name), file_(analysis::canonicalPath(doc.uri)) {}

    std::optional<RenameTarget> find(const NameMeaning& meaning) const {
        switch (meaning.kind) {
            case NameMeaning::Kind::Local: return local(meaning);
            case NameMeaning::Kind::ScriptVariable: return declaredIn(Kind::ScriptVariable, {file_});
            case NameMeaning::Kind::Imported:
                return declaredIn(Kind::ScriptVariable, names_.variableFiles(name_, file_));
            case NameMeaning::Kind::Field: return member(Kind::Field, TypeMemberKind::Field, meaning.type);
            case NameMeaning::Kind::Method: return member(Kind::Method, TypeMemberKind::Method, meaning.type);
            case NameMeaning::Kind::TopLevel: return topLevel();
            case NameMeaning::Kind::Listed:
                if (auto target = topLevel()) return target;
                return declaredIn(Kind::ScriptVariable, names_.variableFiles(name_, file_));
            case NameMeaning::Kind::Alias: return target(Kind::Alias, file_);
            case NameMeaning::Kind::TypeParameter: {
                RenameTarget found = target(Kind::TypeParameter, file_);
                found.scope = meaning.scope;
                return found;
            }
            default: return std::nullopt;
        }
    }

private:
    RenameTarget target(Kind kind, std::string file) const {
        RenameTarget found;
        found.name = name_;
        found.kind = kind;
        found.file = std::move(file);
        return found;
    }

    // With more files the first one: the rename then finds the others and refuses.
    std::optional<RenameTarget> declaredIn(Kind kind, const ProgramNames::Files& files) const {
        if (files.empty()) return std::nullopt;
        const bool isOwn = std::find(files.begin(), files.end(), file_) != files.end();
        return target(kind, isOwn ? file_ : files.front());
    }

    std::optional<RenameTarget> topLevel() const {
        ProgramNames::Files files;
        for (const auto* type : names_.types().find(name_, file_)) files.push_back(type->file);
        return declaredIn(Kind::TopLevel, files.empty() ? names_.functionFiles(name_, file_) : files);
    }

    std::optional<RenameTarget> local(const NameMeaning& meaning) const {
        // In a function `x = 1;` writes the script variable of an imported file, if there is one.
        if (meaning.use.isUntyped) {
            const auto files = names_.variableFiles(name_, file_);
            const auto& imported = names_.imports().importsOf(file_);
            const auto isImported = [&](const std::string& file) { return file != file_ && imported.count(file) > 0; };
            if (std::any_of(files.begin(), files.end(), isImported)) return declaredIn(Kind::ScriptVariable, files);
        }
        RenameTarget found = target(Kind::Local, file_);
        found.use = meaning.use;
        return found;
    }

    std::optional<RenameTarget> member(Kind kind, TypeMemberKind memberKind, const std::string& type) const {
        auto& types = names_.types();
        for (const auto* start : types.find(type, file_)) {
            const auto declaring = types.declaring(*start, name_, memberKind);
            if (declaring.empty()) continue;
            RenameTarget found = target(kind, declaring.front()->file);
            found.type = declaring.front()->name();
            return found;
        }
        return std::nullopt;
    }

    ProgramNames& names_;
    const Document& doc_;
    const std::string& name_;
    const std::string file_;
};

const NameMeaning* meaningAt(const std::vector<NameMeaning>& meanings, std::size_t token) {
    const auto it = std::find_if(meanings.begin(), meanings.end(),
                                 [token](const NameMeaning& meaning) { return meaning.token == token; });
    return it != meanings.end() ? &*it : nullptr;
}

} // namespace

std::optional<RenameTarget> renameTargetAt(ProgramNames& names, const Document& doc, std::size_t token,
                                           std::string& error) {
    const std::string name = utils::tokenText(&doc, doc.tokens[token]);
    const Finder finder(names, doc, name);
    names.loadImportsWith(name, doc);
    const auto meanings = callhier::meaningsOf(doc, name);
    const NameMeaning* meaning = meaningAt(meanings, token);
    if (meaning && meaning->kind == NameMeaning::Kind::Annotation) {
        error = "cannot rename '" + name + "': the names of annotations and their values can't be renamed";
        return std::nullopt;
    }
    std::optional<RenameTarget> target = meaning ? finder.find(*meaning) : std::nullopt;
    if (!target && meaning && meaning->kind != NameMeaning::Kind::BuiltIn) {
        // The document does not import what it uses.
        names.loadAllWith(name);
        names.joinDeclaring(doc, name);
        target = finder.find(*meaning);
        for (const auto& environment : names.environmentsOf(doc)) {
            if (target) break;
            const auto seen = callhier::meaningsOf(doc, name, false, environment);
            if (const auto* known = meaningAt(seen, token)) target = finder.find(*known);
        }
    }
    if (!target) error = "cannot rename '" + name + "': its declaration was not found";
    return target;
}

} // namespace mtype::lsp
