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

        const runtimeTypes::klass::MethodSignature& method() const { return *signature; }

        // `type` of the interface with the type arguments in place of its
        // type parameters: `Func<T, R>` is `Func<Int, String>`.
        std::string resolve(const ::types::UnifiedTypePtr& type) const;

        // What the frame of the lambda returns, for its results to be checked
        // and converted like a method's. "auto" (neither) where that is not
        // known or nothing is returned: void, a type parameter that is not
        // bound here, and a Promise that the run time makes of the result.
        std::string returnType(const CompilerContext& ctx, const ast::LambdaNode& lambda) const;

        // What a lambda with that frame return type expects `result` to be: a
        // generic call infers from it (`Reader r = s -> convert(s)`). The
        // lambda's own expected type is not its result's, so nothing of it is
        // left when a result is no call. A primitive is asked for as its box,
        // which the result is unboxed from.
        static types::ExpectedTypeContext resultContext(const std::string& returnType, const ast::ASTNode* result);

    private:
        const runtimeTypes::klass::MethodSignature* signature = nullptr;
        std::unordered_map<std::string, std::string> bindings;

        bool isKnownType(const CompilerContext& ctx, const std::string& typeText) const;
    };
}
