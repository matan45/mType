#pragma once

#include <string>
#include <unordered_map>

namespace ast { class ASTNode; }
namespace mtype::lsp { class ReceiverTypeResolver; }

namespace mtype::lsp::analysis
{
    struct CompletionScope;
    class TypeHierarchy;

    // Whether the type the language server finds for an expression is the
    // compiler's: not one behind a call that could mean several methods, or a
    // conditional expression. A diagnostic judges only such expressions and
    // leaves the others to the compiler.
    class TypeCertainty
    {
    public:
        // All borrowed.
        TypeCertainty(const TypeHierarchy& hierarchy, const ReceiverTypeResolver& resolver,
                      const CompletionScope& scope);

        bool isCertain(const ast::ASTNode* expression) const;

    private:
        bool judge(const ast::ASTNode* expression) const;
        bool meansOneMethod(const std::string& type, const std::string& method) const;

        const TypeHierarchy& hierarchy_;
        const ReceiverTypeResolver& resolver_;
        const CompletionScope& scope_;
        // An expression is asked about once: `b = a + a; c = b + b; ...` doubles
        // the work with every line otherwise.
        mutable std::unordered_map<const ast::ASTNode*, bool> known_;
    };
}
