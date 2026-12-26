#pragma once

#include <cstddef>
#include <iterator>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <utility>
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
        const ast::nodes::classes::ClassNode* enclosingClass = nullptr;
        // Innermost function, method or constructor — never a lambda, so it
        // can be compared against the enclosing class's members.
        const ast::ASTNode* enclosingCallable = nullptr;

        // Outer to inner, in declaration order; a name may repeat (shadowing).
        const std::vector<ScopeBinding>& bindings() const { return bindings_; }

        // As the innermost one.
        void add(ScopeBinding binding)
        {
            std::size_t& last = lastOf_[binding.name];
            outer_.push_back(std::exchange(last, bindings_.size() + 1));
            bindings_.push_back(std::move(binding));
        }

        // Takes out the bindings from the one at `first` on.
        std::vector<ScopeBinding> removeFrom(std::size_t first)
        {
            const auto from = bindings_.begin() + static_cast<std::ptrdiff_t>(first);
            std::vector<ScopeBinding> removed(std::make_move_iterator(from), std::make_move_iterator(bindings_.end()));
            for (std::size_t i = bindings_.size(); i-- > first;) lastOf_[removed[i - first].name] = outer_[i];
            bindings_.erase(from, bindings_.end());
            outer_.resize(first);
            return removed;
        }

        // The innermost binding of `name`, or null.
        const ScopeBinding* find(const std::string& name) const
        {
            const auto it = lastOf_.find(name);
            return it != lastOf_.end() && it->second > 0 ? &bindings_[it->second - 1] : nullptr;
        }

        // One binding per name, innermost first; shadowed ones are left out.
        std::vector<const ScopeBinding*> visible() const
        {
            std::vector<const ScopeBinding*> result;
            std::unordered_set<std::string> seen;
            for (auto it = bindings_.rbegin(); it != bindings_.rend(); ++it) {
                if (seen.insert(it->name).second) result.push_back(&*it);
            }
            return result;
        }

    private:
        std::vector<ScopeBinding> bindings_;
        // A long file has thousands of script variables: the last binding of a
        // name, and of each binding the one before it of the same name. Both
        // count from 1; 0 for none.
        std::unordered_map<std::string, std::size_t> lastOf_;
        std::vector<std::size_t> outer_;
    };
}
