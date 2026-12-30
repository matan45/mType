#pragma once

#include "../../../mType/value/ParameterType.hpp"

#include <functional>
#include <optional>

namespace ast { class ASTNode; }
namespace vm::compiler::types { class OperandKinds; }

namespace mtype::lsp::analysis
{
    // The type of an operand; nullopt when it is unknown.
    using OperandType = std::function<std::optional<value::ParameterType>(const ast::ASTNode*)>;

    // MYT-744 — the type a unary, binary or `?:` operation has as an argument,
    // as the compiler infers it (TypeInferenceEngine, BoxOperatorPlan); nullopt
    // for any other expression, and when it follows from no operand.
    std::optional<value::ParameterType> operationType(const ast::ASTNode& expression, const OperandType& typeOf,
                                                      const vm::compiler::types::OperandKinds& kinds);
}
