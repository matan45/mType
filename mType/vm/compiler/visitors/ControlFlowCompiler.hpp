#pragma once
#include "CompilerContext.hpp"
#include "ExitCompiler.hpp"
#include "TryStatementHelper.hpp"
#include "../types/NullConditionFacts.hpp"
#include "../../../ast/nodes/statements/IfNode.hpp"
#include "../../../ast/nodes/statements/WhileNode.hpp"
#include "../../../ast/nodes/statements/DoWhileNode.hpp"
#include "../../../ast/nodes/statements/ForNode.hpp"
#include "../../../ast/nodes/statements/ForEachNode.hpp"
#include "../../../ast/nodes/statements/SwitchNode.hpp"
#include "../../../ast/nodes/statements/CaseNode.hpp"
#include "../../../ast/nodes/statements/DefaultCaseNode.hpp"
#include "../../../ast/nodes/statements/BreakNode.hpp"
#include "../../../ast/nodes/statements/ContinueNode.hpp"
#include "../../../ast/nodes/statements/TryNode.hpp"
#include "../../../ast/nodes/statements/CatchNode.hpp"
#include "../../../ast/nodes/statements/ThrowNode.hpp"
#include "../../../ast/nodes/statements/MatchNode.hpp"
#include "../../../ast/nodes/statements/MatchCaseNode.hpp"
#include "../../../ast/nodes/statements/MatchDefaultNode.hpp"
#include "../../../value/ValueType.hpp"
#include <cstddef>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace vm::compiler::visitors
{
    class CaseSubject;

    /**
     * Compiles control flow nodes to bytecode
     * Handles: if, while, do-while, for, foreach, switch, break, continue
     */
    class ControlFlowCompiler
    {
    public:
        explicit ControlFlowCompiler(CompilerContext& context);
        ~ControlFlowCompiler() = default;

        // Control flow compilation methods
        value::Value compileIf(ast::IfNode* node);
        value::Value compileWhile(ast::WhileNode* node);
        value::Value compileDoWhile(ast::DoWhileNode* node);
        value::Value compileFor(ast::ForNode* node);
        value::Value compileForEach(ast::ForEachNode* node);
        value::Value compileSwitch(ast::SwitchNode* node);
        value::Value compileCase(ast::CaseNode* node);
        value::Value compileDefaultCase(ast::DefaultCaseNode* node);
        value::Value compileMatch(ast::MatchNode* node);
        value::Value compileBreak(ast::BreakNode* node);
        value::Value compileContinue(ast::ContinueNode* node);

        // Exception handling compilation methods
        value::Value compileTry(ast::TryNode* node);
        value::Value compileThrow(ast::ThrowNode* node);

    private:
        // A branch or a loop body: a statement with a scope of its own.
        void compileBranch(ast::ASTNode* branch);
        void compileForEachBody(ast::ForEachNode* node);
        // What is known about null after a `while` or `for` (MYT-749).
        void leaveLoop(const types::NullFlowState& afterCondition, const types::NullConditionFacts& facts);
        // The end of a loop in the bytecode: where its breaks and its
        // continues go.
        void endLoop(ast::ASTNode* loop, size_t continueTarget);
        types::NullConditionFacts compileForCondition(ast::ForNode* node);
        void compileForUpdate(ast::ForNode* node);

        // Compile the statement body of a case/default node, emitting per-statement
        // cleanup after each. Shared by the string- and int-switch lowering so the
        // cleanup wiring lives in one place (a missed cleanup on one branch was the
        // exact defect class this consolidation guards against).
        // The body starts from the selector, and from the case above when that
        // one falls through.
        void compileCaseBody(ast::ASTNode* caseNode, const types::NullFlowState& selected);

        // An `if` on the literal `true` or `false`.
        void compileDecidedIf(ast::IfNode* node, bool condition);
        // The `for` without its initialization and scope.
        void compileForLoop(ast::ForNode* node);

        // Switch lowering (ControlFlowCompiler_Switch.cpp).
        void compileStringSwitch(ast::SwitchNode* node, size_t stringCaseCount);
        size_t emitStringSwitchTable(ast::SwitchNode* node, size_t stringCaseCount,
                                     std::vector<size_t>& targetOperandByCase, size_t& defaultCaseIndex);
        void compileValueSwitch(ast::SwitchNode* node);
        types::NullFlowState enterCases();
        // The jump to the body of a case, and what is known about null when it
        // is taken: the labels above it and its own have run (MYT-749).
        struct CaseEntry
        {
            size_t jump = 0;
            types::NullFlowState state;
        };
        std::vector<CaseEntry> emitCaseComparisons(ast::SwitchNode* node, const CaseSubject& subject,
                                                   size_t& defaultCaseIndex);

        // Match lowering (ControlFlowCompiler_Match.cpp).
        void compileMatchCases(ast::MatchNode* node);
        types::NullFlowState enterMatchArm(const ast::nodes::statements::MatchCaseNode& matchCase,
                                           const std::optional<std::string>& subjectKey);
        void emitPatternTest(ast::nodes::statements::MatchCaseNode* matchCase, const CaseSubject& subject);
        void compileMatchBody(ast::nodes::statements::MatchCaseNode* matchCase, const CaseSubject& subject);

        CompilerContext& ctx;
        std::unique_ptr<TryStatementHelper> tryHelper;
        ExitCompiler exits;
    };
}
