#pragma once
#include <string>
#include "CompilerContext.hpp"
#include "../../../ast/ASTNode.hpp"
#include "../types/ExpectedTypeContext.hpp"

namespace vm::compiler::visitors
{
    /**
     * Pushes an expected-type context for the compile of one value and pops
     * it on scope exit. An inactive context pushes nothing, so any outer
     * context stays visible exactly as before.
     */
    class ExpectedTypeScope
    {
    public:
        ExpectedTypeScope(CompilerContext& context, const types::ExpectedTypeContext& expected);
        ~ExpectedTypeScope();

        ExpectedTypeScope(const ExpectedTypeScope&) = delete;
        ExpectedTypeScope& operator=(const ExpectedTypeScope&) = delete;

        // MYT-606: the context an array literal needs to be built with the
        // target's element type (`a = [new Dog()]` on an `Animal[] a` builds
        // an Animal[]), and a lambda with the interface it implements.
        // Unknown for any other value, and for an array literal whose target
        // is no array type.
        static types::ExpectedTypeContext forLiteral(const CompilerContext& context, ast::ASTNode* value,
                                                     const std::string& targetType);

        // MYT-744: the same for a target declared in the code being compiled,
        // whose type parameters are its own: `return v -> v;` as an `Fn<T>`.
        // In an argument they may be the callee's. MYT-752: also for a function
        // call, whose type parameters it can bind: `this.names = empty();`, and
        // for `new Box<>()`.
        static types::ExpectedTypeContext forOwnTarget(const CompilerContext& context, ast::ASTNode* value,
                                                       const std::string& targetType);

        // The context around an `await` for the awaited expression:
        // `Box<Int> box = await empty();`.
        static types::ExpectedTypeContext forAwaited(const CompilerContext& context);

        // MYT-752: the context for the source of a for-each whose variable is
        // declared `elementType`: `for (String s : dogs.each(d -> d.name()))`.
        static types::ExpectedTypeContext forLoopSource(const CompilerContext& context, ast::ASTNode* source,
                                                        const std::string& elementType);

        // The same for `(castType) operand`: `(Box<Dog>) maker.none()`.
        static types::ExpectedTypeContext forCastOperand(const CompilerContext& context, ast::ASTNode* operand,
                                                         const std::string& castType);

        // MYT-606: the context for one element of a literal built as
        // `elementType`; unknown for `Object`, unless it is a lambda.
        static types::ExpectedTypeContext forArrayElement(const CompilerContext& context, ast::ASTNode* element,
                                                          const std::string& elementType);

        // The context for an argument passed to a parameter declared
        // `parameterType`: an object type without type parameters, as call
        // sites always pushed (lambdas need it), else unknown. MYT-606: for a
        // type such as `T[]`, an array literal still gets the context, so it is
        // never given primitive storage the generic callee could store objects into.
        static types::ExpectedTypeContext forArgument(const CompilerContext& context, ast::ASTNode* argument,
                                                      const types::ExpectedParameter& parameter);

    private:
        // A target that does not say what the lambda's method takes and returns
        // hides the outer context, which is not the lambda's.
        static types::ExpectedTypeContext forLambda(const CompilerContext& context, const std::string& targetType);

        // Hides the outer context, too, when the target is not known.
        static types::ExpectedTypeContext forCall(const CompilerContext& context, const std::string& targetType);

        CompilerContext& ctx;
        bool pushed;
    };
}
