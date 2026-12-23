#pragma once
#include <vector>
#include <cstddef>
#include <memory>
#include <string>
#include "../../value/ValueType.hpp"
#include "../../value/ParameterType.hpp"
#include "../../ast/ASTNode.hpp"
#include "../../ast/GenericTypeParameter.hpp"
#include "../../ast/nodes/annotations/AnnotationNode.hpp"
#include "../../types/UnifiedType.hpp"

namespace runtimeTypes::global
{
    using namespace value;
    using namespace ast;

    class FunctionDefinition
    {
    private:
        std::string name;
        ValueType returnType;
        std::string returnClassName;  // For object return types, stores the class/interface name
        std::vector<std::pair<std::string, ParameterType>> parameters;
        std::shared_ptr<ASTNode> body;
        std::vector<ast::GenericTypeParameter> genericTypeParameters;  // Generic type parameters like <T, U>
        bool isAsync;  // NEW: Flag to indicate async function
        std::string library;  // MYT-718: the library it is a stub of, "" for the program's
        std::vector<std::shared_ptr<ast::nodes::annotations::AnnotationNode>> annotations;  // NEW: Annotations for this function

        // MYT-110: per-parameter annotations, parallel to `parameters`.
        std::vector<std::vector<std::shared_ptr<ast::nodes::annotations::AnnotationNode>>> parameterAnnotations;

        // MYT-359: declared return type for LSP receiver-type inference
        // (mirrors MethodDefinition::unifiedReturnType). Populated by
        // SymbolRegistrationVisitor when it sees the function declaration.
        ::types::UnifiedTypePtr unifiedReturnType;

    public:
        const std::string& getName() const { return name; }

        explicit FunctionDefinition(const std::string& n) : name(n), returnType(ValueType::VOID), returnClassName(""), body(nullptr), isAsync(false) {}

        explicit FunctionDefinition(const std::string& n, ValueType retType, const std::vector<std::pair<std::string, ParameterType>>& params)
            : name(n), returnType(retType), returnClassName(""), parameters(params), body(nullptr), isAsync(false) {}

        // Constructor with return class name support
        explicit FunctionDefinition(const std::string& n, ValueType retType, const std::string& retClassName, const std::vector<std::pair<std::string, ParameterType>>& params)
            : name(n), returnType(retType), returnClassName(retClassName), parameters(params), body(nullptr), isAsync(false) {}

        // Backward compatibility constructor for old ValueType parameters
        explicit FunctionDefinition(const std::string& n, ValueType retType, const std::vector<std::pair<std::string, ValueType>>& params)
            : name(n), returnType(retType), returnClassName(""), parameters(ParameterTypeConverter::fromValueTypeVector(params)), body(nullptr), isAsync(false) {}

        ValueType getReturnType() const { return returnType; }
        void setReturnType(ValueType type) { returnType = type; }

        const std::string& getReturnClassName() const { return returnClassName; }
        void setReturnClassName(const std::string& className) { returnClassName = className; }

        // MYT-359: unified return type, mirrors MethodDefinition's accessors.
        ::types::UnifiedTypePtr getUnifiedReturnType() const { return unifiedReturnType; }
        void setUnifiedReturnType(::types::UnifiedTypePtr type) { unifiedReturnType = std::move(type); }
        bool hasUnifiedReturnType() const { return unifiedReturnType != nullptr; }
        
        const std::vector<std::pair<std::string, ParameterType>>& getParameters() const { return parameters; }
        void setParameters(const std::vector<std::pair<std::string, ParameterType>>& params) { parameters = params; }

        // NEW: Alias for clarity in overload resolution code
        const std::vector<std::pair<std::string, ParameterType>>& getParametersWithTypes() const { return parameters; }

        // Backward compatibility methods for old ValueType format
        std::vector<std::pair<std::string, ValueType>> getParametersAsValueType() const {
            return ParameterTypeConverter::toValueTypeVector(parameters);
        }
        void setParameters(const std::vector<std::pair<std::string, ValueType>>& params) {
            parameters = ParameterTypeConverter::fromValueTypeVector(params);
        }
        
        size_t getParameterCount() const { return parameters.size(); }

        std::shared_ptr<ASTNode> getBody() const { return body; }
        void setBody(std::shared_ptr<ASTNode> bodyNode) { body = bodyNode; }

        // Generic type support
        const std::vector<ast::GenericTypeParameter>& getGenericTypeParameters() const { return genericTypeParameters; }
        void setGenericTypeParameters(const std::vector<ast::GenericTypeParameter>& genTypeParams) { genericTypeParameters = genTypeParams; }
        bool isGeneric() const { return !genericTypeParameters.empty(); }

        // NEW: Async support
        bool getIsAsync() const { return isAsync; }
        void setIsAsync(bool async) { isAsync = async; }

        bool isFromLibrary() const { return !library.empty(); }
        const std::string& getLibrary() const { return library; }
        void setLibrary(const std::string& name) { library = name; }

        // NEW: Annotation methods
        const std::vector<std::shared_ptr<ast::nodes::annotations::AnnotationNode>>& getAnnotations() const { return annotations; }
        void addAnnotation(std::shared_ptr<ast::nodes::annotations::AnnotationNode> annotation) { annotations.push_back(annotation); }
        bool hasAnnotation(const std::string& annotationName) const {
            for (const auto& annotation : annotations) {
                if (annotation->getName() == annotationName) {
                    return true;
                }
            }
            return false;
        }
        std::shared_ptr<ast::nodes::annotations::AnnotationNode> getAnnotation(const std::string& annotationName) const {
            for (const auto& annotation : annotations) {
                if (annotation->getName() == annotationName) {
                    return annotation;
                }
            }
            return nullptr;
        }

        // MYT-110: per-parameter annotations
        const std::vector<std::vector<std::shared_ptr<ast::nodes::annotations::AnnotationNode>>>&
        getParameterAnnotations() const { return parameterAnnotations; }

        void setParameterAnnotations(
            std::vector<std::vector<std::shared_ptr<ast::nodes::annotations::AnnotationNode>>> annotationsByIndex)
        {
            parameterAnnotations = std::move(annotationsByIndex);
            parameterAnnotations.resize(parameters.size());
        }

        const std::vector<std::shared_ptr<ast::nodes::annotations::AnnotationNode>>&
        getParameterAnnotations(size_t paramIndex) const
        {
            static const std::vector<std::shared_ptr<ast::nodes::annotations::AnnotationNode>> empty;
            if (paramIndex >= parameterAnnotations.size()) return empty;
            return parameterAnnotations[paramIndex];
        }

        bool hasParameterAnnotation(size_t paramIndex, const std::string& name) const
        {
            for (const auto& a : getParameterAnnotations(paramIndex))
                if (a && a->getName() == name) return true;
            return false;
        }

        std::shared_ptr<ast::nodes::annotations::AnnotationNode>
        getParameterAnnotation(size_t paramIndex, const std::string& name) const
        {
            for (const auto& a : getParameterAnnotations(paramIndex))
                if (a && a->getName() == name) return a;
            return nullptr;
        }
    };
}
