#pragma once
#include <functional>
#include <memory>
#include <string>
#include "../../../ast/NodeClassesDeclaration.hpp"

namespace ast { class ASTNode; }
namespace environment { class Environment; }
namespace runtimeTypes::klass { class ClassDefinition; }
namespace vm::compiler::types { class TypeInferenceEngine; }

namespace vm::compiler::analysis
{
    /**
     * Whether evaluating an expression can change a variable, a field or an
     * element: it holds an assignment, `++` / `--`, or something that runs
     * other code (a call, `new`, `await`, an object joined to a string, whose
     * toString() is called). A lambda is only created, its body does not run.
     * A method of a value class is known and may only compute (ComputingMembers).
     */
    class EffectScan
    {
    public:
        // The value class a type names, nullptr for any other type.
        using ValueClassOf =
            std::function<std::shared_ptr<runtimeTypes::klass::ClassDefinition>(const std::string& typeName)>;

        EffectScan(const types::TypeInferenceEngine& inference, ValueClassOf valueClassOf);

        bool mayChangeState(ast::ASTNode* expression) const;

        // Whether an expression stores to `variable`, which holds an object of
        // the value class `valueClass`: an assignment, `++`, a store to one of
        // its fields or a call of a method that changes it. What a lambda in
        // the expression does counts too, it may run at once.
        static bool mayStoreTo(ast::ASTNode* expression, const std::string& variable,
                               const std::string& valueClass, const environment::Environment& environment);

    private:
        const types::TypeInferenceEngine& typeInference;
        const ValueClassOf valueClassOf;

        // A call or `new`, without its receiver and arguments.
        bool onlyComputes(ast::ASTNode* call) const;
        bool callsToString(ast::BinaryOpNode* operation) const;
    };
}
