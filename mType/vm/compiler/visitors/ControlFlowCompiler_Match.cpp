#include "ControlFlowCompiler.hpp"
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <vector>
#include "CaseSubject.hpp"
#include "ElementRead.hpp"
#include "GenericScopeHelper.hpp"
#include "StatementCleanup.hpp"
#include "../types/NullAssignmentScan.hpp"
#include "../types/NullFactKey.hpp"
#include "../validation/DuplicateCaseCheck.hpp"
#include "../../bytecode/OpCode.hpp"

// Match statements: the stored value is tested against each pattern in turn,
// and the first one that fits runs its body.
namespace vm::compiler::visitors
{
    using ast::nodes::statements::MatchCaseNode;
    using ast::nodes::statements::MatchDefaultNode;
    using ast::nodes::statements::PatternKind;

    namespace
    {
        // The expressions of the value patterns.
        std::vector<ast::ASTNode*> labelsOf(const ast::MatchNode& node)
        {
            std::vector<ast::ASTNode*> labels;
            for (const auto& entry : node.getCases())
            {
                auto* matchCase = dynamic_cast<MatchCaseNode*>(entry.get());
                if (matchCase && matchCase->getPatternKind() == PatternKind::VALUE)
                {
                    labels.push_back(matchCase->getValueExpression());
                }
            }
            return labels;
        }

        // Whether the test of an arm assigns the variable or field that the
        // match is on: the arms go on with the stored value, which is no
        // longer what the variable holds.
        bool assignsSubject(const MatchCaseNode& matchCase, const std::string& subjectKey)
        {
            const auto assigned = types::NullAssignmentScan::keysAssignedIn({matchCase.getValueExpression()});
            return std::any_of(assigned.begin(), assigned.end(), [&](const std::string& key) {
                return types::NullFactKey::mayBeBelow(subjectKey, key);
            });
        }
    }

    value::Value ControlFlowCompiler::compileMatch(ast::MatchNode* node)
    {
        ElementRead::setTakesNull(node->getExpression(), true);
        node->getExpression()->accept(ctx.visitor);
        ctx.variableTracker.beginScope();
        compileMatchCases(node);
        ctx.variableTracker.endScope();
        return std::monostate{};
    }

    void ControlFlowCompiler::compileMatchCases(ast::MatchNode* node)
    {
        CaseSubject subject(ctx, node);
        const std::vector<ast::ASTNode*> labels = labelsOf(*node);
        subject.requireComparable(labels);
        validation::DuplicateCaseCheck::requireDistinct(*node);
        subject.store(labels);

        // MYT-749: an arm runs after the ones above it did not fit.
        auto subjectKey = types::NullFactKey::ofValue(node->getExpression());
        types::NullFlowState unmatched = ctx.nullNarrowing.state();
        types::NullFlowState ends = types::NullFlowState::unreachable();

        std::vector<size_t> endJumps;
        for (const auto& entry : node->getCases())
        {
            ctx.nullNarrowing.setState(unmatched);
            ctx.variableTracker.beginScope();  // what an arm declares is its own
            if (auto* matchCase = dynamic_cast<MatchCaseNode*>(entry.get()))
            {
                emitPatternTest(matchCase, subject);
                const size_t jumpToNext = ctx.emitter.emitJump(bytecode::OpCode::JUMP_IF_FALSE);
                if (subjectKey && assignsSubject(*matchCase, *subjectKey))
                {
                    subjectKey.reset();
                }
                unmatched = enterMatchArm(*matchCase, subjectKey);
                compileMatchBody(matchCase, subject);
                endJumps.push_back(ctx.emitter.emitJump(bytecode::OpCode::JUMP));
                ctx.emitter.patchJump(jumpToNext);
            }
            else if (auto* defaultCase = dynamic_cast<MatchDefaultNode*>(entry.get()))
            {
                statementCleanup::compileStatement(ctx, defaultCase->getBody());
                unmatched.leave();
                endJumps.push_back(ctx.emitter.emitJump(bytecode::OpCode::JUMP));
            }
            ends.join(ctx.nullNarrowing.state());
            ctx.variableTracker.endScope();
        }
        ends.join(unmatched);
        ctx.nullNarrowing.setState(ends);
        for (const size_t jump : endJumps)
        {
            ctx.emitter.patchJump(jump);
        }
    }

    // What is known about null in the arm, after its test; returns what is known
    // when the pattern does not fit.
    types::NullFlowState ControlFlowCompiler::enterMatchArm(const MatchCaseNode& matchCase,
                                                            const std::optional<std::string>& subjectKey)
    {
        types::NullFlowState unmatched = ctx.nullNarrowing.state();
        if (subjectKey && matchCase.getPatternKind() == PatternKind::NULL_PATTERN)
        {
            ctx.nullNarrowing.narrowToNonNull(*subjectKey);
            unmatched = ctx.nullNarrowing.state();
            ctx.nullNarrowing.invalidate(*subjectKey);
        }
        else if (subjectKey && matchCase.getPatternKind() == PatternKind::TYPE)
        {
            ctx.nullNarrowing.narrowToNonNull(*subjectKey);
        }
        return unmatched;
    }

    // Pushes whether the pattern fits.
    void ControlFlowCompiler::emitPatternTest(ast::nodes::statements::MatchCaseNode* matchCase,
                                              const CaseSubject& subject)
    {
        switch (matchCase->getPatternKind())
        {
        case PatternKind::VALUE:  // case expr ->
            subject.emitComparison(matchCase->getValueExpression(), matchCase);
            break;
        case PatternKind::TYPE:  // case TypeName varName ->
            subject.load(matchCase);
            emitInstanceOf(ctx, matchCase->getTypeName(), matchCase);
            break;
        case PatternKind::NULL_PATTERN:  // case null ->
            subject.load(matchCase);
            ctx.emitter.emitWithLocation(bytecode::OpCode::PUSH_NULL, matchCase);
            ctx.emitter.emitWithLocation(bytecode::OpCode::EQ, matchCase);
            break;
        }
    }

    // A type pattern binds its variable for the body.
    void ControlFlowCompiler::compileMatchBody(ast::nodes::statements::MatchCaseNode* matchCase,
                                               const CaseSubject& subject)
    {
        if (matchCase->getPatternKind() != PatternKind::TYPE)
        {
            statementCleanup::compileStatement(ctx, matchCase->getBody());
            return;
        }
        ctx.variableTracker.declareLocal(matchCase->getBindingName(), value::ValueType::OBJECT,
                                         matchCase->getTypeName());
        ctx.functionFrameManager.updateMaxLocalSlot(ctx.variableTracker.getNextLocalSlot());
        size_t slot = ctx.variableTracker.getNextLocalSlot() - 1;
        if (ctx.functionFrameManager.isInFunction())
        {
            slot -= ctx.functionFrameManager.currentFrame().localStartSlot;
        }
        subject.load(matchCase);
        ctx.emitter.emitWithLocation(bytecode::OpCode::STORE_LOCAL, static_cast<uint64_t>(slot), matchCase);
        ctx.emitter.emitWithLocation(bytecode::OpCode::POP, matchCase);
        statementCleanup::compileStatement(ctx, matchCase->getBody());
    }
}
