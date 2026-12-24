#pragma once

#include <optional>
#include <string>
#include <vector>

namespace ast { class ASTNode; }
namespace mtype::lsp { class ReceiverTypeResolver; }

namespace mtype::lsp::analysis
{
    // MYT-428 — what member completion at a CompletionParse placeholder lists
    // the members of, read off the placeholder node itself rather than the
    // text of the caret's line. So multi-line chains (`b\n  .get()\n  .|`),
    // a caret on the line after `a.`, `super.m().` and `((Foo) x).` all get
    // their receiver, the parse having already delimited it.
    struct CompletionReceiver
    {
        enum class Kind
        {
            Expression,   // `<expr>.|`: members of the expression's type
            StaticClass,  // `Cls::|`: the class's statics
            Super         // `super.|`: the enclosing class's parent
        };

        Kind kind = Kind::Expression;
        // Kind::Expression: the receiver node. Borrows the CompletionParse
        // roots, so keep its CompletionContext alive.
        const ast::ASTNode* expression = nullptr;
        // Kind::StaticClass: the name left of the `::` (`Cls` of `Cls::|`).
        std::string className;
        bool isStatic = false;
    };

    // The receiver of a placeholder in member position:
    //   MemberAccessNode / MethodCallNode            -> Expression (getObject())
    //   SuperMemberAccessNode / SuperMethodCallNode  -> Super
    //   VariableNode / FunctionCallNode "Cls::P"     -> StaticClass
    //     (parseScopeResolution folds `Cls::x` into one name)
    // nullopt for a bare name or a free call: not a member position.
    std::optional<CompletionReceiver> completionReceiverOf(const ast::ASTNode* placeholder);

    // The spellings of the types the receiver's members are looked up on
    // ("Box<Int>", "Foo[]"; several for a type parameter with several bounds),
    // none when it can't be typed. `resolver` must carry the CompletionScope of
    // the same parse.
    std::vector<std::string> receiverTypeNames(const CompletionReceiver& receiver,
                                               const ReceiverTypeResolver& resolver);
}
