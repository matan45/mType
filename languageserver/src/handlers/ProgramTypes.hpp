#pragma once

#include "../analysis/ImportGraph.hpp"
#include "../analysis/ReferenceCandidates.hpp"
#include "../analysis/TypeGraphFacts.hpp"

#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace mtype::lsp::analysis { class WorkspaceTypeGraph; }

namespace mtype::lsp {

// A class or interface: its name, and the file that declares it.
struct ProgramType {
    std::string file;  // canonical path
    analysis::TypeFacts facts;

    const std::string& name() const { return facts.decl.name; }
    // Null when the type inherits the member, or has none of that name.
    const analysis::TypeMember* member(const std::string& name, analysis::TypeMemberKind kind) const;
    // Whether no overload of the method is one of the objects.
    bool isStatic(const std::string& method) const;
    bool hasAnnotation(const std::string& name) const;
};

// By name and file, for the same answer each time.
std::vector<const ProgramType*> inOrder(const std::unordered_set<const ProgramType*>& types);

// MYT-756 — the types of the programs around a file. Two programs may each
// have a type of the same name; the type graph of the workspace keeps apart
// only those whose imports name them. Here a name means what it means in the
// file that uses it. Files are canonical paths; the results live as long as
// this object.
class ProgramTypes {
public:
    using Types = std::vector<const ProgramType*>;

    // `graph` may be null. Borrows everything.
    ProgramTypes(const analysis::ReferenceCandidates& candidates, const analysis::WorkspaceTypeGraph* graph,
                 analysis::ImportGraph& imports);

    // The type that `name` means in `file`: its own, one that it imports, or
    // one of a program with that file. Several only when such programs differ.
    Types find(const std::string& name, const std::string& file);

    // The types of that name that one of `files` declares.
    Types named(const std::string& name, const analysis::ImportGraph::Files& files);

    // The nearest types that declare the member, from `type` upwards.
    Types declaring(const ProgramType& type, const std::string& member, analysis::TypeMemberKind kind);

    // `type` and all that extend or implement it, at any distance.
    Types below(const ProgramType& type);

    // `type` and all that it extends or implements, at any distance.
    Types above(const ProgramType& type);

    // Those whose method is the same one as that of `type`, because one
    // overrides or implements the other: also in a common subtype that never
    // names it.
    Types sharing(const ProgramType& type, const std::string& method);

    // Another type of that name in a program with `type`; null for none. The
    // compiler accepts two interfaces that say the same.
    const ProgramType* twinOf(const ProgramType& type);

    // Whether a file declares every type above `type`, or the language does.
    bool knowsAllAbove(const ProgramType& type);

    // Those in the programs of `file` that declare the member.
    Types withMember(const std::string& file, const std::string& member, analysis::TypeMemberKind kind);

private:
    void load(const analysis::ImportGraph::Files& files);
    std::vector<analysis::TypeFacts> factsOf(const std::string& file) const;
    Types supertypes(const ProgramType& type);

    const analysis::ReferenceCandidates& candidates_;
    const analysis::WorkspaceTypeGraph* graph_;
    analysis::ImportGraph& imports_;
    std::unordered_map<std::string, std::vector<ProgramType>> byFile_;  // of every file that was loaded
    std::unordered_map<std::string, Types> byName_;
    std::unordered_map<std::string, Types> bySupertype_;  // the name of the supertype
};

} // namespace mtype::lsp
