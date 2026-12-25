#include "ConcatSegments.hpp"
#include <utility>
#include "../../../ast/nodes/expressions/BoolNode.hpp"
#include "../../../ast/nodes/expressions/FloatNode.hpp"
#include "../../../ast/nodes/expressions/IntegerNode.hpp"
#include "../../../ast/nodes/expressions/StringNode.hpp"
#include "../../runtime/utils/ValueConcat.hpp"

namespace vm::compiler::visitors
{
    namespace
    {
        std::optional<std::string> textOf(ast::ASTNode* node)
        {
            using vm::runtime::utils::ValueConcat;
            if (const auto* text = dynamic_cast<ast::StringNode*>(node)) return text->getValue();
            if (const auto* number = dynamic_cast<ast::IntegerNode*>(node))
                return ValueConcat::toString(value::Value(static_cast<int64_t>(number->getValue())));
            if (const auto* number = dynamic_cast<ast::FloatNode*>(node))
                return ValueConcat::toString(value::Value(static_cast<double>(number->getValue())));
            if (const auto* flag = dynamic_cast<ast::BoolNode*>(node))
                return ValueConcat::toString(value::Value(static_cast<bool>(flag->getValue())));
            return std::nullopt;
        }
    }

    std::vector<ConcatSegment> joinLiterals(const std::vector<ast::ASTNode*>& operands)
    {
        std::vector<ConcatSegment> segments;
        for (auto* operand : operands)
        {
            auto text = textOf(operand);
            if (text && !segments.empty() && segments.back().text) *segments.back().text += *text;
            else segments.push_back({operand, std::move(text)});
        }
        return segments;
    }
}
