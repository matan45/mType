#pragma once

#include "ProgramNames.hpp"
#include "RenameTarget.hpp"
#include "../protocol/CancellationToken.hpp"

#include <cstddef>
#include <memory>
#include <optional>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace mtype::lsp {

// Whether a file is one of the standard library, whose names the compiler and
// the runtime know: below a folder `lib`, or in the package mTypeLib.
bool isOfStandardLibrary(const std::string& file);

// `token` in `a.token`, `a?.token` and `A::token`.
bool isBehindReceiver(const Document& doc, std::size_t token);

// MYT-756 — every place that a rename has to edit: in the files of all
// programs with the declaration, open or closed. Each place with the name is
// decided by what it means there. One that can't be decided fails the rename:
// it would be edited wrongly, or left out.
class RenameScope {
public:
    // Loads the files with the target's name. Borrows `names`.
    RenameScope(ProgramNames& names, RenameTarget target, const CancellationToken& cancellation);

    // URI → indices of the tokens to edit, in the order of the text. False,
    // with `error` for the user, when the target can't be renamed.
    using Tokens = std::unordered_map<std::string, std::vector<std::size_t>>;
    bool collect(Tokens& tokens, std::string& error);

    // The methods that @Getter and @Setter generate for the target, a field.
    std::vector<RenameTarget> accessors() const;

    // Known once the places are collected: of a member the types that declare
    // it, and the files where the target can be used.
    const RenameTarget& target() const { return target_; }
    const std::unordered_set<const ProgramType*>& family() const { return family_; }
    const std::unordered_set<std::string>& connected() const { return connected_; }

private:
    enum class Answer { Yes, No, Unknown };
    // Of a member that a `type` in `file` has.
    struct Receiver {
        const std::string& type;
        const std::string& file;
        const Document& doc;
        bool isCall = false;
    };

    bool isRenameable(std::string& error);
    bool hasRenameableFamily(std::string& error);
    std::string reasonAgainst(const ProgramType& type) const;
    bool isDeclaredOnce(std::string& error);
    void connect();
    bool usesBuilder(std::string& error);
    bool collectIn(const Document& doc, std::vector<std::size_t>& tokens, std::string& error);

    // Whether a place means the target.
    Answer answer(const Document& doc, const callhier::NameMeaning& meaning);
    Answer answerOfDeclared(const Document& doc, const callhier::NameMeaning& meaning);
    Answer answerOfFiles(const ProgramNames::Files& files);
    Answer answerOfMember(const Receiver& receiver);
    Answer answerOfLocal(const Document& doc, const callhier::NameMeaning& meaning);
    // The same with what the programs know, and at last by the name alone.
    Answer answerInPrograms(const Document& doc, const callhier::NameMeaning& meaning);
    Answer answerByName(const Document& doc, std::size_t token);
    Answer answerOfAnyType(bool call);
    // What `decide` gives for the first place that asks.
    template <typename Decide>
    Answer remembered(const std::string& question, Decide decide);

    std::string refusal(const std::string& reason) const;

    ProgramNames& names_;
    const RenameTarget target_;
    const CancellationToken& cancellation_;
    const ProgramType* owner_ = nullptr;             // of a member
    std::unordered_set<const ProgramType*> family_;  // the types whose member is the target
    analysis::ImportGraph::Files connected_;         // the files of the programs with the target
    std::string reason_;                             // for the last Unknown, "" when there is no better one
    // The constructors with a parameter that fills the target, a field.
    std::optional<std::unordered_set<const ::ast::ASTNode*>> filling_;

    // What is known about the document at hand.
    struct Known {
        Answer answer = Answer::Unknown;
        std::string reason;
    };
    struct Seen {
        std::string file;  // canonical path
        std::unordered_map<std::string, Known> answers;  // by question
        // What its places mean in each program with it, once that is asked.
        std::optional<std::vector<std::vector<callhier::NameMeaning>>> byPrograms;
    };
    Seen seen_;
};

} // namespace mtype::lsp
