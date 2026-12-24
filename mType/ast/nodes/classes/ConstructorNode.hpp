#pragma once
#include "../../ASTNode.hpp"
#include <cstddef>
#include "../../AccessModifier.hpp"
#include "../../../value/ValueType.hpp"
#include "../../../value/ParameterType.hpp"
#include "../annotations/AnnotationNode.hpp"
#include <string>
#include <vector>
#include <memory>

namespace ast::nodes::classes
{
    using namespace value;

    class SuperConstructorCallNode; // Forward declaration

    class ConstructorNode : public ASTNode
    {
    private:
        std::vector<std::pair<std::string, ParameterType>> parametersWithTypes;
        std::shared_ptr<ASTNode> body;
        std::unique_ptr<SuperConstructorCallNode> superInitializer;
        AccessModifier accessModifier;
        std::vector<std::shared_ptr<annotations::AnnotationNode>> annotations;

        // MYT-110: per-parameter annotations, parallel to parametersWithTypes.
        std::vector<std::vector<std::shared_ptr<annotations::AnnotationNode>>> parameterAnnotations;

    public:
        // Constructor with ParameterType (preserves class/interface information)
        explicit ConstructorNode(std::vector<std::pair<std::string, ParameterType>> params,
                                 std::shared_ptr<ASTNode> constructorBody,
                                 AccessModifier modifier = AccessModifier::PUBLIC,
                                 const SourceLocation& loc = SourceLocation());

        // Computed property - derives from parametersWithTypes
        // Returns by value for thread-safety (removed cache)
        [[deprecated("Use getParametersWithTypes() instead")]]
        std::vector<std::pair<std::string, ValueType>> getParameters() const;

        // NEW: Get parameters with full type information
        const std::vector<std::pair<std::string, ParameterType>>& getParametersWithTypes() const;
        bool hasParametersWithTypes() const;

        // Safe getter - returns shared_ptr
        [[nodiscard]] std::shared_ptr<ASTNode> getBody() const;

        // For code that just needs to read
        [[nodiscard]] ASTNode* getBodyPtr() const;

        void setBody(std::shared_ptr<ASTNode> constructorBody);

        // Super initializer accessors
        void setSuperInitializer(std::unique_ptr<SuperConstructorCallNode> superCall);
        [[nodiscard]] SuperConstructorCallNode* getSuperInitializer() const noexcept;
        [[nodiscard]] bool hasSuperInitializer() const noexcept;

        // Whether the first statement is `this(...)`: the constructor it calls
        // runs the parent's constructor and the field initializers.
        [[nodiscard]] bool startsWithThisCall() const;

        AccessModifier getAccessModifier() const;
        void setAccessModifier(AccessModifier modifier);

        size_t getParameterCount() const;

        // MYT-108: per-constructor annotations
        void addAnnotation(std::shared_ptr<annotations::AnnotationNode> annotation)
        {
            annotations.push_back(std::move(annotation));
        }
        const std::vector<std::shared_ptr<annotations::AnnotationNode>>& getAnnotations() const
        {
            return annotations;
        }

        // MYT-110: per-parameter annotation accessors (definitions in .cpp
        // — matches MethodNode/FunctionNode convention per CLAUDE.md).
        const std::vector<std::vector<std::shared_ptr<annotations::AnnotationNode>>>& getParameterAnnotations() const;
        void setParameterAnnotations(
            std::vector<std::vector<std::shared_ptr<annotations::AnnotationNode>>> annotationsByIndex);
        const std::vector<std::shared_ptr<annotations::AnnotationNode>>& getParameterAnnotations(size_t paramIndex) const;

        Value accept(ASTVisitor<Value>& visitor) override;
        std::unique_ptr<ASTNode> clone() const override;
    };
}
