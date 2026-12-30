#pragma once
#include <string>
#include "CompilerContext.hpp"
#include "../../../ast/nodes/expressions/LambdaNode.hpp"
#include "../../../environment/registry/InterfaceDefinition.hpp"

namespace vm::compiler::visitors
{
    /**
     * MYT-744: whether a lambda fits the type its place asks for: Object, or
     * an interface with one method, own or inherited, that takes as many
     * parameters. Asked where a lambda is compiled, so it holds for a
     * declaration, an assignment, an argument, a field, an array element and a
     * return value alike; only declarations were checked.
     */
    class LambdaTargetCheck
    {
    public:
        // Throws a TypeException when the expected type is known and does not fit.
        static void require(const CompilerContext& ctx, const ast::LambdaNode& lambda);

    private:
        // `interfaceName` is the interface with its type arguments.
        static void requireMethod(const CompilerContext& ctx, const std::string& interfaceName,
                                  const runtimeTypes::klass::InterfaceDefinition& interfaceDef,
                                  const ast::LambdaNode& lambda);
        // What `type` is instead of an interface; "" when it takes a lambda or is not known.
        static std::string otherKind(const CompilerContext& ctx, const std::string& type);
    };
}
