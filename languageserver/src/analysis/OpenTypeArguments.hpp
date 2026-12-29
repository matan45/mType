#pragma once

#include "../../../mType/vm/bytecode/BytecodeProgram.hpp"

#include <memory>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace ast { class ASTNode; }
namespace ast::nodes::classes { class MethodCallNode; }
namespace ast::nodes::functions { class FunctionCallNode; }
namespace environment { class Environment; }
namespace runtimeTypes::global { class FunctionDefinition; }

namespace mtype::lsp::analysis
{
    struct CompletionScope;
    class OperandTypes;
    class TypeHierarchy;

    // Calls of a generic function or method without type arguments for which the
    // compiler (TypeArgumentInference) finds none: no argument says what they
    // are, or two arguments disagree.
    //
    // The compiler also asks what the result is used for. That is not known
    // here, so a type parameter in the result type counts as said, and one over
    // which two arguments disagree too, unless the call is a statement of its
    // own, whose result nothing uses.
    class OpenTypeArguments
    {
    public:
        // Where the call is, borrowed.
        struct Place
        {
            OperandTypes& types;
            const CompletionScope& scope;
            bool isStatement;
        };

        // Borrowed.
        OpenTypeArguments(const environment::Environment& environment, const TypeHierarchy& hierarchy);

        // By the name alone: most calls need no closer look.
        bool isCandidate(const ast::nodes::functions::FunctionCallNode& call) const;
        bool isCandidate(const ast::nodes::classes::MethodCallNode& call) const;

        // For a candidate. Both throw the compiler's TypeException, and are
        // silent when it is not certain which function or method runs.
        void check(const ast::nodes::functions::FunctionCallNode& call, const Place& place) const;
        void check(const ast::nodes::classes::MethodCallNode& call, const Place& place) const;

    private:
        using Signature = vm::bytecode::BytecodeProgram::FunctionMetadata;
        struct Call
        {
            std::string kind;  // "function" or "method", for the message
            std::string name;
            const std::vector<std::unique_ptr<ast::ASTNode>>& arguments;
            const errors::SourceLocation& location;
        };

        void requireTypeArguments(const Call& call, const Signature& signature, const Place& place) const;
        // Whether what the result is used for may say a type that disagreeing
        // arguments share: `Pair<Object> p = pair(dog, rock);`. Not for a number,
        // which is no Object, or for a `Box<T>` that is a Box<Dog> and a Box<Cat>.
        bool mayBeSaidByUse(const Signature& signature, const std::vector<std::string>& argumentTypes,
                            const Place& place) const;

        const environment::Environment& environment_;
        const TypeHierarchy& hierarchy_;
        // The generic functions without an overload, and the names of all
        // generic methods.
        std::unordered_map<std::string, std::shared_ptr<runtimeTypes::global::FunctionDefinition>> genericFunctions_;
        std::unordered_set<std::string> genericMethods_;

        void collectFunctions();
        void collectMethods();
    };
}
