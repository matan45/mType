#pragma once
#include "../../ASTNode.hpp"
#include "../../VisibilityModifier.hpp"
#include "../../../value/ValueType.hpp"
#include <string>
#include <memory>

namespace ast::nodes::statements
{
    class AssignmentNode : public ASTNode
    {
    private:
        std::string variableName;
        std::unique_ptr<ASTNode> value;
        value::ValueType variableType;
        std::string className;  // Store class name for OBJECT types
        bool isFinal;
        bool isStatic;
        bool nullableType = false; // Whether the declared type is nullable (T?)
        // MYT-612: set by the compiler when this untyped `x = value;` declared
        // the local x (MYT-609 inferred local), so analyses that run later
        // (lambda capture modes) know it is a declaration, not a store.
        bool declaresInferredLocal = false;
        VisibilityModifier visibility;

    public:
        explicit AssignmentNode(const std::string& varName, std::unique_ptr<ASTNode> val,
                                value::ValueType type = value::ValueType::VOID,
                                const std::string& clsName = "",
                                bool isFinalVar = false, bool isStaticVar = false,
                                const SourceLocation& loc = SourceLocation());

        const std::string& getVariableName() const;
        ASTNode* getValue() const;
        value::ValueType getVariableType() const;
        const std::string& getClassName() const;
        bool getIsFinal() const;
        bool getIsStatic() const;
        VisibilityModifier getVisibility() const;

        void setVariableName(const std::string& varName);
        void setValue(std::unique_ptr<ASTNode> val);
        void setVariableType(value::ValueType type);
        void setClassName(const std::string& clsName);
        void setIsFinal(bool isFinalVar);
        void setIsStatic(bool isStaticVar);
        void setNullableType(bool isNullable);
        bool isNullableType() const;
        void markDeclaresInferredLocal() { declaresInferredLocal = true; }
        bool getDeclaresInferredLocal() const { return declaresInferredLocal; }
        void setVisibility(VisibilityModifier vis);

        value::Value accept(ASTVisitor<value::Value>& visitor) override;
        std::unique_ptr<ASTNode> clone() const override;
    };
}
