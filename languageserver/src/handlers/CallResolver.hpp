#pragma once

#include "CallSites.hpp"

#include <functional>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

namespace environment { class Environment; }
namespace mtype::lsp::analysis { class ScopeResolver; class WorkspaceTypeGraph; }

namespace mtype::lsp::callhier {

// A declaration that a call can mean.
struct ResolvedTarget {
    std::string kind;       // kKindFunction, kKindMethod or kKindConstructor
    std::string className;  // of a method or constructor
    std::string name;       // of a function or method
    bool isStatic = false;
    bool isExact = false;   // of `super.m()`: runs this method, never an override
};

// The function or method whose name is declared at `pos`. Read from the
// tokens: the locations of these nodes are not those of their names.
std::optional<ResolvedTarget> declarationAt(const Document& doc, const Position& pos);

// MYT-756 — what the calls of some documents mean, over the declarations of
// those documents. A call is resolved in its own document: through its scope
// and its imports, so a class that the documents lack does not matter. Names
// alone decide where that gives nothing: a receiver without a known type, or
// a parent that the file does not import.
class CallResolver {
public:
    // `graph` may be null; it knows parents that no document here declares.
    // Borrows the ASTs of the documents.
    CallResolver(const DocumentManager& documents, const std::vector<std::string>& uris,
                 const analysis::WorkspaceTypeGraph* graph);

    struct DeclaredType {
        TypeNode node;
        std::string uri;
    };
    // The one of the first document that declares it; an empty node if none does.
    DeclaredType findType(const std::string& name) const;

    // Several only when the receiver's type is unknown: each class with such a method.
    // `scopes` is a walk over `doc` with its environment: one for all its calls.
    std::vector<ResolvedTarget> resolve(const Document& doc, const AstPath& call,
                                        analysis::ScopeResolver& scopes) const;

    // The types below `owner` that declare `method`: a call of it can end there.
    std::vector<std::string> overridesOf(const std::string& owner, const std::string& method) const;

    // Whether `type` extends or implements `ancestor`, at any distance.
    bool isBelow(const std::string& type, const std::string& ancestor) const;

private:
    // Where `name` is declared for a call on `type`: in an ancestor, mostly.
    static std::string ownerOf(const Document& doc, const std::string& type, const std::string& name);

    std::vector<ResolvedTarget> functionCall(const Document& doc, const AstPath& path,
                                             const nf::FunctionCallNode& call, analysis::ScopeResolver& scopes) const;
    std::vector<ResolvedTarget> superCall(const Document& doc, const AstPath& path,
                                          const nc::SuperMethodCallNode& call) const;
    std::vector<ResolvedTarget> instanceCall(const Document& doc, const AstPath& path,
                                             const nc::MethodCallNode& call, analysis::ScopeResolver& scopes) const;

    // The nearest type with a method `name` that `fits`, from `start` upwards.
    using MethodTest = std::function<bool(const std::string& owner, const MethodDecl& method)>;
    std::vector<ResolvedTarget> nearestMethod(const std::string& start, const std::string& name,
                                              const MethodTest& fits) const;

    bool isBelow(const DeclaredType& type, const std::string& ancestor) const;
    std::vector<std::string> supertypesOf(const std::string& type, const Document* seenFrom) const;

    const DocumentManager& documents_;
    const analysis::WorkspaceTypeGraph* graph_;
    std::unordered_map<std::string, DeclaredType> types_;
    std::unordered_map<std::string, std::vector<DeclaredType>> typesByMethod_;  // method name → types
};

} // namespace mtype::lsp::callhier
