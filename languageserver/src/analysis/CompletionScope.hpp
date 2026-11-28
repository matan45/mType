#pragma once

#include <string>
#include <unordered_set>
#include <vector>

#include "../../../mType/types/UnifiedType.hpp"

namespace ast { class ASTNode; }
namespace ast::nodes::classes { class ClassNode; }

namespace mtype::lsp::analysis
{
    // MYT-427 — what a name at the caret can bind to, as ScopeResolver reads
    // it off the caret's ancestor chain in a CompletionParse AST.

    enum class BindingKind
    {
        Local,            // a declaration (`Foo f = ...;`), incl. an untyped first assignment
        Parameter,        // function, method or constructor parameter
        LambdaParameter,
        LoopVariable,     // `for (int i = ...;;)` init and `for (Foo f : xs)`
        CatchVariable,
        PatternVariable   // `case Foo f ->` in a match
    };

    struct ScopeBinding
    {
        std::string name;
        BindingKind kind = BindingKind::Local;
        // Null when unknown (an untyped lambda parameter, an untyped first
        // assignment whose right-hand side can't be typed).
        ::types::UnifiedTypePtr type;
        bool nullable = false;  // declared `Foo? f` (display only)
        bool global = false;    // a top-level script variable
        const ast::ASTNode* declaration = nullptr;
        // The right-hand side of an untyped first assignment (`x = new Foo();`),
        // typed after the walk; null otherwise.
        const ast::ASTNode* initializer = nullptr;
    };

    // Borrows the CompletionParse AST it was resolved from: keep that alive.
    struct CompletionScope
    {
        // Outer to inner, in declaration order; a name may repeat (shadowing).
        std::vector<ScopeBinding> bindings;
        const ast::nodes::classes::ClassNode* enclosingClass = nullptr;
        // Innermost function, method or constructor — never a lambda, so it
        // can be compared against the enclosing class's members.
        const ast::ASTNode* enclosingCallable = nullptr;

        // The innermost binding of `name`, or null.
        const ScopeBinding* find(const std::string& name) const
        {
            for (auto it = bindings.rbegin(); it != bindings.rend(); ++it) {
                if (it->name == name) return &*it;
            }
            return nullptr;
        }

        // One binding per name, innermost first; shadowed ones are left out.
        std::vector<const ScopeBinding*> visible() const
        {
            std::vector<const ScopeBinding*> result;
            std::unordered_set<std::string> seen;
            for (auto it = bindings.rbegin(); it != bindings.rend(); ++it) {
                if (seen.insert(it->name).second) result.push_back(&*it);
            }
            return result;
        }
    };
}
