#pragma once
#include <memory>
#include <string>
#include <vector>
#include "CompilerContext.hpp"
#include "../types/ExpectedTypeContext.hpp"
#include "../../../ast/ASTNode.hpp"
#include "../../../ast/nodes/classes/ClassNode.hpp"
#include "../../../environment/registry/ClassDefinition.hpp"

namespace vm::compiler::visitors
{
    /**
     * MYT-606: compiles the arguments of every call against the callee's
     * declared parameter types. A primitive is boxed for its box class and the
     * reverse, an int argument for a float parameter is widened, and a literal
     * is built as the parameter's type.
     *
     * The lookups below take the single overload with that many arguments,
     * for callers that have not resolved one.
     */
    class TypedArgumentCompiler
    {
    public:
        using Arguments = std::vector<std::unique_ptr<ast::ASTNode>>;
        using ClassPtr = std::shared_ptr<runtimeTypes::klass::ClassDefinition>;

        // `parameters` may be empty (unknown callee). A native converts an int
        // for a float itself: `widens` is false for it.
        static void compile(CompilerContext& ctx, const Arguments& arguments,
                            const std::vector<types::ExpectedParameter>& parameters, bool widens = true);
        static void compileOne(CompilerContext& ctx, ast::ASTNode* argument, const types::ExpectedParameter& parameter,
                               bool widens = true);

        // The single method `name` (instance or static) taking `argCount`
        // arguments, from the nearest class in `classDef`'s parent chain
        // that declares the name.
        static std::vector<std::string> methodParameters(const ClassPtr& classDef, const std::string& name,
                                                         size_t argCount);

        // The same for the class being compiled, from its AST (its own
        // registry entry is not complete while its bodies compile).
        static std::vector<std::string> classNodeMethodParameters(ast::ClassNode* classNode, const std::string& name,
                                                                  size_t argCount, bool isStatic);
    };
}
