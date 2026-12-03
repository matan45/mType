#pragma once
#include "AssignmentTarget.hpp"
#include "CompilerContext.hpp"
#include <cstddef>
#include <memory>
#include "../../../ast/nodes/classes/FieldNode.hpp"
#include "../../../environment/registry/ClassDefinition.hpp"
#include "../../../ast/nodes/statements/AssignmentNode.hpp"
#include "../../../ast/nodes/statements/BlockNode.hpp"
#include "../../../ast/nodes/statements/ProgramNode.hpp"
#include "../../../ast/nodes/statements/IfNode.hpp"
#include "../../../ast/nodes/statements/WhileNode.hpp"
#include "../../../ast/nodes/statements/ForNode.hpp"
#include "../../../ast/nodes/statements/TryNode.hpp"
#include "../../../ast/nodes/statements/CatchNode.hpp"
#include "../../../ast/nodes/functions/ReturnNode.hpp"
#include "../../../value/ValueType.hpp"
#include <vector>

namespace vm::compiler::visitors
{
    /**
     * Compiles statement nodes to bytecode
     * Handles: declarations, assignments, blocks, programs
     */
    class StatementCompiler
    {
    public:
        explicit StatementCompiler(CompilerContext& context);
        ~StatementCompiler() = default;

        // Statement compilation methods
        value::Value compileAssignment(ast::AssignmentNode* node);
        value::Value compileBlock(ast::BlockNode* node);
        value::Value compileProgram(ast::ProgramNode* node);

    private:
        CompilerContext& ctx;

        // MYT-604: the field an unqualified `name = value` inside a method
        // stores to: one declared by the current class (AST), else the
        // nearest ancestor's (registry, looked up by the parent's raw name;
        // MYT-498). Empty outside a class method or when no field matches.
        struct AssignableField
        {
            ast::FieldNode* ownField = nullptr;
            std::shared_ptr<runtimeTypes::klass::ClassDefinition> declaringParent;
            std::shared_ptr<runtimeTypes::klass::FieldDefinition> inheritedField;
            explicit operator bool() const { return ownField || inheritedField; }
        };
        AssignableField findAssignableField(const std::string& name) const;

        // Helper methods for compileAssignment
        // MYT-608/609: what an untyped `name = value` stores to, in the store's
        // order: a static field, a local of the current frame, a field of the
        // current class, a global, else a new type-inferred local (inside a
        // function) or an error.
        AssignmentTarget resolveAssignmentTarget(const std::string& name) const;
        void validateClassOrInterfaceType(ast::AssignmentNode* node);
        void validateLambdaAssignment(ast::AssignmentNode* node, bool isReassignment,
                                     const std::string& existingClassName);
        void validateReassignmentType(ast::AssignmentNode* node, const AssignmentTarget& target);
        bool compileAssignedValue(ast::AssignmentNode* node, ast::ASTNode* value,
                                  bool isReassignment, const std::string& existingClassName);
        std::string reassignmentTargetType(ast::AssignmentNode* node, bool isReassignment,
                                           const std::string& existingClassName) const;
        // Declaration (`T x = value`, value already compiled): validates the value
        // against the declared type and emits the auto-unbox call when a Box value
        // initializes a primitive variable.
        void validateDeclarationValue(ast::AssignmentNode* node, ast::ASTNode* value, bool autoBoxed);
        void emitDeclarationAutoUnbox(ast::ASTNode* value, value::ValueType varType,
                                      value::ValueType valueType, const std::string& valueClassName);
        void emitVariableDeclaration(ast::AssignmentNode* node);
        void emitVariableReassignment(ast::AssignmentNode* node, const AssignmentTarget& target);
        void emitStaticFieldStore(ast::AssignmentNode* node);
        void emitLocalStore(ast::AssignmentNode* node, const AssignmentTarget& target);
        void emitFieldStore(ast::AssignmentNode* node);
        // A new local of the current frame, initialized from the value on the
        // stack: a typed declaration in a function, or MYT-609's `x = value;`.
        void declareAndStoreLocal(ast::AssignmentNode* node, value::ValueType type,
                                  const std::string& className, bool nullable);

        // Helper for lambda return type validation
        std::vector<ast::nodes::functions::ReturnNode*> collectReturnStatements(ast::ASTNode* node);

        // Phase 4: Auto-boxing helper
        // Returns true if auto-boxing was applied and bytecode was emitted
        bool tryEmitAutoBoxing(ast::ASTNode* valueNode, const std::string& targetClassName);

        // Check if a statement node is an expression that leaves a value on the stack
        bool isExpressionStatement(ast::ASTNode* node) const;

        // Emit the trailing POP needed to keep the operand stack clean after a
        // statement, covering two cases: (1) expression statements flagged by
        // `isExpressionStatement`, (2) statements whose last emitted opcode is
        // STORE_LOCAL — the runtime's handleStoreLocal re-pushes the stored
        // value, and for local vars used as statements nothing consumes it.
        // `offsetBefore` is `ctx.program.getCurrentOffset()` captured before
        // the statement's accept() call.
        void emitStatementCleanup(ast::ASTNode* stmt, size_t offsetBefore);
    };
}
