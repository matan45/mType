#pragma once
#include "../../../ast/NodeClassesDeclaration.hpp"

namespace ast { class ASTNode; }
namespace vm::compiler::types { class TypeInferenceEngine; }

namespace vm::compiler::analysis
{
    /**
     * Whether evaluating an expression can change a variable, a field or an
     * element: it holds an assignment, `++` / `--`, or something that runs
     * other code (a call, `new`, `await`, an object joined to a string, whose
     * toString() is called). A lambda is only created, its body does not run.
     */
    class EffectScan
    {
    public:
        explicit EffectScan(const types::TypeInferenceEngine& inference);

        bool mayChangeState(ast::ASTNode* expression) const;

    private:
        const types::TypeInferenceEngine& typeInference;

        bool callsToString(ast::BinaryOpNode* operation) const;
    };
}
