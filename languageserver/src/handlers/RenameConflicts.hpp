#pragma once

#include "ProgramNames.hpp"
#include "RenameScope.hpp"
#include "../analysis/EnclosingTypes.hpp"
#include "../analysis/TokenScopes.hpp"
#include "../protocol/CancellationToken.hpp"

#include <cstddef>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace mtype::lsp {

// MYT-756 — whether what a rename changes can get its new name, or that is
// taken: declared where the two would clash, hide each other or be one method,
// or used where it would mean the renamed one from then on. In doubt it is
// taken.
class RenameConflicts {
public:
    // For a scope that has collected its places. Borrows `names` and `scope`.
    RenameConflicts(ProgramNames& names, const RenameScope& scope, std::string newName,
                    const CancellationToken& cancellation);

    // Why the name can't be given, with the place that has it; "" when it is free.
    std::string find(const RenameScope::Tokens& edited);

private:
    // A document that has the new name, or places to edit.
    struct View {
        explicit View(const Document& document);

        const Document& doc;
        std::string file;  // canonical path
        analysis::EnclosingTypes types;
        analysis::TokenScopes scopes;
        std::vector<std::size_t> edits;             // tokens in their order, those behind a receiver left out
        std::vector<analysis::TokenRange> regions;  // where a local that is renamed is visible
    };

    void findFiles();
    std::vector<const Document*> documents() const;
    View viewOf(const Document& doc, const std::vector<std::size_t>& edits) const;
    std::vector<analysis::TokenRange> regionsOf(const View& view, const std::vector<std::size_t>& edits) const;

    // Each gives the reason, "" for none.
    std::string ofSpelling() const;
    std::string ofDeclarations();
    std::string ofMembers();
    std::string ofTypes(const std::string& name);
    std::string ofGeneratedTypes();
    std::string ofFunctions();
    std::string ofScriptVariables();
    std::string atNewName(const View& view);
    std::string atEdits(const View& view);
    std::string ofMembersAround(const View& view, const std::string& type);

    // Whether a place with the new name is in the way.
    bool isInTheWay(const View& view, const callhier::NameMeaning& meaning) const;
    bool isInTheWayOfVariable(const View& view, const callhier::NameMeaning& meaning) const;
    bool isInTheWayOfScriptVariable(const View& view, const callhier::NameMeaning& meaning) const;
    bool isInTheWayOfField(const View& view, const callhier::NameMeaning& meaning) const;
    bool isInTheWayOfType(const View& view, const callhier::NameMeaning& meaning) const;

    bool isCallable(const Document& doc, const callhier::NameMeaning& meaning) const;
    bool isInFamily(const View& view, std::size_t token) const;
    bool hidesAnEdit(const View& view, const callhier::NameMeaning& meaning) const;
    bool isVariable() const;
    bool isFunction() const;

    ProgramNames& names_;
    const RenameScope& scope_;
    const RenameTarget& target_;
    const std::string newName_;
    const CancellationToken& cancellation_;
    bool isType_ = false;                            // a class or interface is renamed
    bool isDeclared_ = false;                        // the programs have a function of the new name
    std::unordered_set<std::size_t> counts_;         // of parameters, of the renamed method or function
    std::unordered_set<const ProgramType*> below_;   // the types that have the renamed member
    std::unordered_map<std::string, std::unordered_set<std::string>> belowIn_;  // their names, by file
    analysis::ImportGraph::Files files_;             // those where the new name counts
};

} // namespace mtype::lsp
