#include "DuplicateCaseCheck.hpp"

#include <cmath>
#include <cstdint>
#include <cstring>
#include <utility>
#include "../../../ast/utils/AstChildren.hpp"
#include "../../../ast/nodes/expressions/BoolNode.hpp"
#include "../../../ast/nodes/expressions/FloatNode.hpp"
#include "../../../ast/nodes/expressions/IntegerNode.hpp"
#include "../../../ast/nodes/expressions/NullNode.hpp"
#include "../../../ast/nodes/expressions/StringNode.hpp"
#include "../../../ast/nodes/expressions/UnaryExpNode.hpp"
#include "../../../ast/nodes/statements/CaseNode.hpp"
#include "../../../ast/nodes/statements/DefaultCaseNode.hpp"
#include "../../../ast/nodes/statements/MatchCaseNode.hpp"
#include "../../../ast/nodes/statements/MatchDefaultNode.hpp"
#include "../../../ast/nodes/statements/MatchNode.hpp"
#include "../../../ast/nodes/statements/SwitchNode.hpp"
#include "../../../errors/TypeException.hpp"

namespace vm::compiler::validation
{
    using ast::nodes::statements::MatchCaseNode;
    using ast::nodes::statements::MatchDefaultNode;
    using ast::nodes::statements::PatternKind;

    namespace
    {
        const std::string NULL_VALUE = "null";

        std::string intValue(int64_t value)
        {
            return "number " + std::to_string(value);
        }

        std::string floatValue(double value)
        {
            // Below 2^53 a whole float equals exactly one int.
            constexpr double EXACT_INT_LIMIT = 9007199254740992.0;
            if (std::abs(value) < EXACT_INT_LIMIT && value == std::floor(value))
            {
                return intValue(static_cast<int64_t>(value));
            }
            uint64_t bits = 0;
            std::memcpy(&bits, &value, sizeof bits);
            return "float " + std::to_string(bits);
        }

        // A text that is the same for equal labels; nothing for a label whose
        // value is not known.
        std::optional<std::string> valueOf(ast::ASTNode* label)
        {
            if (auto* integer = dynamic_cast<ast::IntegerNode*>(label)) return intValue(integer->getValue());
            if (auto* number = dynamic_cast<ast::FloatNode*>(label)) return floatValue(number->getValue());
            if (auto* text = dynamic_cast<ast::StringNode*>(label)) return "string " + text->getValue();
            if (auto* flag = dynamic_cast<ast::BoolNode*>(label)) return flag->getValue() ? "true" : "false";
            if (dynamic_cast<ast::NullNode*>(label)) return NULL_VALUE;

            // `-1` is a minus in front of a literal.
            auto* unary = dynamic_cast<ast::UnaryOpNode*>(label);
            if (!unary || unary->getOperator() != token::TokenType::MINUS) return std::nullopt;
            if (auto* number = dynamic_cast<ast::FloatNode*>(unary->getOperand())) return floatValue(-number->getValue());
            auto* integer = dynamic_cast<ast::IntegerNode*>(unary->getOperand());
            if (!integer || integer->getValue() == INT64_MIN) return std::nullopt;
            return intValue(-integer->getValue());
        }

        std::string placeOf(const ast::SourceLocation& location)
        {
            return "line " + std::to_string(location.getLine()) + ", column " + std::to_string(location.getColumn());
        }

        void throwDuplicate(const std::string& message, const ast::SourceLocation& location)
        {
            throw errors::TypeException(message, location);
        }
    }

    DuplicateCaseCheck::DuplicateCaseCheck(Report report)
        : report(std::move(report))
    {
    }

    void DuplicateCaseCheck::requireDistinct(const ast::SwitchNode& node)
    {
        DuplicateCaseCheck(throwDuplicate).check(node);
    }

    void DuplicateCaseCheck::requireDistinct(const ast::MatchNode& node)
    {
        DuplicateCaseCheck(throwDuplicate).check(node);
    }

    void DuplicateCaseCheck::checkAll(ast::ASTNode* node)
    {
        if (auto* switchNode = dynamic_cast<ast::SwitchNode*>(node))
        {
            check(*switchNode);
        }
        else if (auto* matchNode = dynamic_cast<ast::MatchNode*>(node))
        {
            check(*matchNode);
        }
        ast::utils::AstChildren::forEach(node, [this](ast::ASTNode* child) { checkAll(child); });
    }

    void DuplicateCaseCheck::check(const ast::SwitchNode& node)
    {
        Seen seen;
        for (const auto& part : node.getCases())
        {
            if (auto* caseNode = dynamic_cast<ast::CaseNode*>(part.get()))
            {
                addLabel(seen, valueOf(caseNode->getValue()), caseNode->getValue()->getLocation());
            }
            else if (dynamic_cast<ast::DefaultCaseNode*>(part.get()))
            {
                addDefault(seen, part->getLocation());
            }
        }
    }

    void DuplicateCaseCheck::check(const ast::MatchNode& node)
    {
        Seen seen;
        for (const auto& part : node.getCases())
        {
            if (dynamic_cast<MatchDefaultNode*>(part.get()))
            {
                addDefault(seen, part->getLocation());
                continue;
            }
            auto* matchCase = dynamic_cast<MatchCaseNode*>(part.get());
            if (!matchCase || matchCase->getPatternKind() == PatternKind::TYPE)
            {
                continue;
            }
            if (matchCase->getPatternKind() == PatternKind::NULL_PATTERN)
            {
                addLabel(seen, NULL_VALUE, matchCase->getLocation());
                continue;
            }
            auto* label = matchCase->getValueExpression();
            addLabel(seen, valueOf(label), label->getLocation());
        }
    }

    void DuplicateCaseCheck::addLabel(Seen& seen, const std::optional<std::string>& value,
                                      const ast::SourceLocation& location)
    {
        if (!value)
        {
            return;
        }
        const auto [first, isNew] = seen.labels.emplace(*value, location);
        if (!isNew)
        {
            report("Duplicate case label: the case on " + placeOf(first->second) + " has the same value", location);
        }
    }

    void DuplicateCaseCheck::addDefault(Seen& seen, const ast::SourceLocation& location)
    {
        if (seen.defaultPart)
        {
            report("Duplicate 'default': the first one is on " + placeOf(*seen.defaultPart), location);
            return;
        }
        seen.defaultPart = location;
    }
}
