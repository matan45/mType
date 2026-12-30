#pragma once
#include "CompilerContext.hpp"
#include "../../../ast/nodes/expressions/ArrayCreationNode.hpp"
#include "../../../ast/nodes/expressions/ArrayLiteralNode.hpp"
#include "../../../ast/nodes/expressions/IndexAccessNode.hpp"
#include "../../../ast/nodes/statements/IndexAssignmentNode.hpp"
#include "../../../value/ValueType.hpp"
#include <string>

namespace vm::compiler::visitors
{
    /**
     * Compiles array operations to bytecode
     * Handles: array creation, array literals, index access, index assignment
     */
    class ArrayCompiler
    {
    public:
        explicit ArrayCompiler(CompilerContext& context);
        ~ArrayCompiler() = default;

        // Array compilation methods
        value::Value compileArrayCreation(ast::ArrayCreationNode* node);
        value::Value compileArrayLiteral(ast::ArrayLiteralNode* node);
        value::Value compileIndexAccess(ast::IndexAccessNode* node);
        value::Value compileIndexAssignment(ast::IndexAssignmentNode* node);

    private:
        CompilerContext& ctx;

        // Array literals: element-type checks that throw before any bytecode
        // is emitted, then one DUP / index / value / ARRAY_SET per element.
        void validateLiteralElements(ast::ArrayLiteralNode* node, const std::string& elementType);
        void requireNonNullElements(ast::ArrayLiteralNode* node, const std::string& elementType);
        void emitNewArray(const std::string& elementType, ast::ASTNode* node);
        void emitLiteralElements(ast::ArrayLiteralNode* node, const std::string& elementType);

        // Index assignment.
        bool tryEmitAutoBoxedElement(ast::IndexAssignmentNode* node, const std::string& elementType);
        void validateElementStore(const std::string& elementType, ast::ASTNode* value,
                                  const ast::SourceLocation& location);
        void validatePrimitiveElementStore(const std::string& elementType, ast::ASTNode* value,
                                           const ast::SourceLocation& location);
    };
}
