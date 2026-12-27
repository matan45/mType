#pragma once
#include <optional>
#include <string>
#include <unordered_map>
#include "CompilerContext.hpp"
#include "../types/ExpectedTypeContext.hpp"
#include "../../../ast/nodes/expressions/LambdaNode.hpp"
#include "../../../environment/registry/InterfaceDefinition.hpp"

namespace vm::compiler::visitors
{
    /**
     * The interface method a lambda implements, as the expected type names it:
     * for `Reader<Int> r = x -> ...` Reader's method with T bound to Int.
     */
    class LambdaTarget
    {
    public:
        // None when the lambda's place does not say what is expected, or the
        // method takes another number of parameters.
        static std::optional<LambdaTarget> of(const CompilerContext& ctx, const ast::LambdaNode& lambda);

        // The interface type the lambda is at run time: "Fn<Int, T>", or only
        // "Fn" when the type arguments are not known where it is made, as in
        // an argument whose type names type parameters of the callee. Empty
        // when no interface is expected.
        static std::string runtimeType(const CompilerContext& ctx);

        const runtimeTypes::klass::MethodSignature& method() const { return *signature; }

        // Whether `typeText` names a type parameter that the call around the
        // lambda leaves open.
        static bool isOpen(const std::string& typeText);

        // `type` of the interface with the type arguments in place of its
        // type parameters: `Func<T, R>` is `Func<Int, String>`.
        std::string resolve(const ::types::UnifiedTypePtr& type) const;

        // What the frame of the lambda returns, for its results to be checked
        // and converted like a method's; "auto" (neither) where that is not
        // known, as for a type parameter that is not bound here. An async
        // lambda gives a Promise: an error where the method returns another
        // type, void and Object aside.
        std::string returnType(const CompilerContext& ctx, const ast::LambdaNode& lambda) const;

        // The type "auto" stands for in returnType, or "" where it names type
        // parameters of the method itself. An array is left out: its literal
        // would be created with that element type.
        std::string uncheckedReturnType() const;

        // What a lambda with that frame return type expects `result` to be: a
        // generic call infers from it (`Reader r = s -> convert(s)`). The
        // lambda's own expected type is not its result's, so nothing of it is
        // left when a result is no call. A primitive is asked for as its box,
        // which the result is unboxed from.
        static types::ExpectedTypeContext resultContext(const std::string& returnType, const ast::ASTNode* result);

    private:
        const runtimeTypes::klass::MethodSignature* signature = nullptr;
        std::string interfaceName;
        std::unordered_map<std::string, std::string> bindings;

        bool isKnownType(const CompilerContext& ctx, const std::string& typeText) const;
        // Whether `typeText` names a type parameter the method declares.
        bool namesOwnParameter(const std::string& typeText) const;
        // The frame's return type for an async lambda that implements a method
        // with the return type `type`, which is no Promise<X>.
        std::string asyncReturnType(const CompilerContext& ctx, const std::string& type,
                                    const ast::LambdaNode& lambda) const;
    };
}
