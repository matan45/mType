#pragma once

#include "OverloadChoice.hpp"
#include "ReceiverTypeResolver.hpp"
#include "TypeCertainty.hpp"
#include "../../../mType/value/ParameterType.hpp"
#include "../../../mType/vm/compiler/types/TypeValidator.hpp"

#include <memory>
#include <optional>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace mtype::lsp { struct Document; }

namespace mtype::lsp::analysis
{
    struct CompletionScope;
    class TypeHierarchy;

    // MYT-756 — the types of the operands in one callable of a document, with the
    // names the compiler has for them: `int` for a `T extends Int` is Int, and
    // an imported alias is the class it stands for.
    class OperandTypes
    {
    public:
        using Names = std::unordered_map<std::string, std::string>;

        struct Operand
        {
            value::ValueType type = value::ValueType::VOID;
            std::string className;  // of an object or an array
        };

        // All borrowed. `scope` may change as long as its class and callable
        // stay: every expression is asked about where it stands.
        OperandTypes(const Document& doc, const TypeHierarchy& hierarchy, const Names& importedNames,
                     const CompletionScope& scope);

        OperandTypes(const OperandTypes&) = delete;
        OperandTypes& operator=(const OperandTypes&) = delete;

        // VOID when the type is not certain or its class is not known.
        Operand of(const ast::ASTNode* expression);

        // Whether the declared type of the variable, field or call has a `?`.
        bool isDeclaredNullable(const ast::ASTNode* expression) const;

        // Whether the declared type is a type parameter in scope; `of` gives
        // its bound for one that is bounded by a number, Bool or String.
        bool isOfTypeParameter(const ast::ASTNode* expression) const;

        // The types of the arguments of a call; nullopt when one is not certain
        // or is a type parameter.
        std::optional<std::vector<value::ParameterType>> ofArguments(
            const std::vector<std::unique_ptr<ast::ASTNode>>& arguments);

        // Whether `typeName`, read in a declaration that may stand in another
        // file, names the same types here: that file may import one under
        // another name.
        bool isSameHere(const std::string& typeName, const std::unordered_set<std::string>& typeParameters) const;

        // The operation was reported; what is made of its result is not.
        void forget(const ast::ASTNode* operation);

        const vm::compiler::types::TypeValidator& validator() const { return validator_; }
        const ReceiverTypeResolver& resolver() const { return resolver_; }
        bool isCertain(const ast::ASTNode* expression) const { return certainty_.isCertain(expression); }

    private:
        value::ParameterType typeOf(const ast::ASTNode* expression);
        value::ParameterType named(value::ParameterType type) const;
        std::string nameOf(const std::string& written) const;

        const TypeHierarchy& hierarchy_;
        const Names& importedNames_;
        const CompletionScope& scope_;
        const ReceiverTypeResolver resolver_;
        const OverloadChoice choice_;
        const TypeCertainty certainty_;
        vm::compiler::types::TypeValidator validator_;
        // Asked once: every `+` of `a + b + c + ...` needs all before it.
        std::unordered_map<const ast::ASTNode*, value::ParameterType> known_;
    };
}
