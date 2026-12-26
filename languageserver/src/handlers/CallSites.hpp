#pragma once

#include "DeclarationNodes.hpp"

#include <cstddef>
#include <functional>
#include <optional>
#include <string>
#include <vector>

// The calls of a document, each with the nodes around it. Like
// DeclarationNodes.hpp only for src/handlers.
namespace mtype::lsp::callhier {

// The nodes from the program down to one node, both included. Borrows the AST.
using AstPath = std::vector<const ::ast::ASTNode*>;

// Visits every node, an outer one before those in it. The path is only valid
// during the visit; copy it to keep it.
void forEachNode(const Document& doc, const std::function<void(const AstPath&)>& visit);

// The same for the calls: of a function or method, `new C(...)`, `this(...)`,
// `super(...)` and `super.m(...)`.
void forEachCall(const Document& doc, const std::function<void(const AstPath&)>& visit);

// The class or interface around a call; false in top-level code.
TypeNode enclosingType(const AstPath& path);

// The function, method or constructor around a call, null in top-level code.
// Never a lambda: a call in one belongs to the callable around it.
const ::ast::ASTNode* enclosingCallable(const AstPath& path);

// The name of the function, method or class that is called, without a
// qualifier or type arguments. For `this(...)` and `super(...)` that of the
// class and its parent; "" when there is none.
std::string calledName(const AstPath& path);

// Where the call names what it calls: `run` in `a.run(1)`, `super` in
// `super(1)`.
Range callNameRange(const Document& doc, const ::ast::ASTNode& call);

// The index of that name in the tokens; none when the text has no such name,
// as for the `new Int(1)` that boxes the 1 in `Int i = 1;`.
std::optional<std::size_t> callNameToken(const Document& doc, const ::ast::ASTNode& call);

// The call whose name is at `pos`, where `word` stands; empty when there is none.
AstPath callAt(const Document& doc, const Position& pos, const std::string& word);

} // namespace mtype::lsp::callhier
