#pragma once
#include <cstddef>
#include <string>
#include <utility>
#include "DefinitionOrigin.hpp"
#include "../../ast/GenericTypeParameter.hpp"
#include "../../ast/nodes/annotations/AnnotationNode.hpp"
#include "../../types/UnifiedType.hpp"
#include "../../value/ValueType.hpp"
#include <vector>
#include <memory>

// Forward declarations
namespace runtimeTypes::klass {
    class ClassDefinition;
}

namespace ast::nodes::expressions {
    class LambdaNode;
    class LambdaInterfaceInvocationNode;
}

namespace runtimeTypes::klass {
    
    // Method signature for interface methods
    struct MethodSignature {
        std::string name;
        ::types::UnifiedTypePtr returnType;
        bool returnNullable = false;  // MYT-608: declared `?` (returnType drops it)
        std::vector<std::pair<std::string, ::types::UnifiedTypePtr>> parameters;
        // MYT-615: each parameter's declared `?`, parallel to `parameters`
        // (their unified types drop it).
        std::vector<bool> parameterNullable;
        std::vector<ast::GenericTypeParameter> genericParameters;
        // MYT-651: `function async m()`, the method's retained annotations, and
        // each parameter's retained annotations, parallel to `parameters`
        // (no `this` slot).
        bool isAsync = false;
        std::vector<std::shared_ptr<ast::nodes::annotations::AnnotationNode>> annotations;
        std::vector<std::vector<std::shared_ptr<ast::nodes::annotations::AnnotationNode>>> parameterAnnotations;

        bool isParameterNullable(size_t index) const {
            return index < parameterNullable.size() && parameterNullable[index];
        }

        const std::vector<std::shared_ptr<ast::nodes::annotations::AnnotationNode>>&
        getParameterAnnotations(size_t index) const {
            static const std::vector<std::shared_ptr<ast::nodes::annotations::AnnotationNode>> none;
            return index < parameterAnnotations.size() ? parameterAnnotations[index] : none;
        }
    };
    
    class InterfaceDefinition {
    private:
        std::string name;
        std::vector<MethodSignature> methodSignatures;
        std::vector<ast::GenericTypeParameter> genericParameters;
        std::vector<std::string> extendsInterfaces; // Interface inheritance
        bool isGenericInterface;
        bool finalInterface; // NEW: Final modifier to prevent extension
        // MYT-545: the declaration's retained annotations (`@X interface I`).
        std::vector<std::shared_ptr<ast::nodes::annotations::AnnotationNode>> annotations;

    public:
        const std::string& getName() const { return name; }

        InterfaceDefinition(const std::string& n,
                           const std::vector<ast::GenericTypeParameter>& generics = {},
                           const std::vector<std::string>& extendedInterfaces = {})
            : name(n), genericParameters(generics), extendsInterfaces(extendedInterfaces),
              isGenericInterface(!generics.empty()), finalInterface(false) {}

        void addMethodSignature(const MethodSignature& signature) {
            methodSignatures.push_back(signature);
        }

        const std::vector<MethodSignature>& getMethodSignatures() const {
            return methodSignatures;
        }

        bool hasMethod(const std::string& methodName) const {
            for (const auto& sig : methodSignatures) {
                if (sig.name == methodName) return true;
            }
            return false;
        }

        /**
         * Whether a lambda can implement this interface: it extends no other
         * and has a single method, not counting redeclared methods of Object
         * (every value has those, as in Java).
         */
        bool isFunctionalInterface() const { return getFunctionalMethod() != nullptr; }

        // The method a lambda implements; nullptr if not a functional interface.
        const MethodSignature* getFunctionalMethod() const;

        // Whether the method is one of Object's that this interface only
        // redeclares: it is not the method a lambda implements. An interface
        // whose only method is e.g. `toString(): string` declares its own.
        bool redeclaresObjectMethod(const std::string& methodName, size_t paramCount) const;
    
        /**
         * Create anonymous class from lambda for this interface
         */
        std::shared_ptr<ClassDefinition> createLambdaImplementation(
            ast::nodes::expressions::LambdaNode* lambda,
            const std::string& fullInterfaceName = "") const;

        // Interface inheritance support
        void addExtendedInterface(const std::string& interfaceName) {
            extendsInterfaces.push_back(interfaceName);
        }

        const std::vector<std::string>& getExtendedInterfaces() const {
            return extendsInterfaces;
        }

        bool extendsInterface(const std::string& interfaceName) const {
            for (const auto& extendedInterface : extendsInterfaces) {
                if (extendedInterface == interfaceName) return true;
            }
            return false;
        }

        // Method signature compatibility checking - const version
        const MethodSignature* findMethod(const std::string& methodName, size_t paramCount) const {
            for (const auto& sig : methodSignatures) {
                if (sig.name == methodName && sig.parameters.size() == paramCount) {
                    return &sig;
                }
            }
            return nullptr;
        }

        // Method signature compatibility checking - non-const version
        MethodSignature* findMethod(const std::string& methodName, size_t paramCount) {
            for (auto& sig : methodSignatures) {
                if (sig.name == methodName && sig.parameters.size() == paramCount) {
                    return &sig;
                }
            }
            return nullptr;
        }

        bool isGeneric() const { return isGenericInterface; }
        size_t getGenericParameterCount() const { return genericParameters.size(); }
        const std::vector<ast::GenericTypeParameter>& getGenericParameters() const {
            return genericParameters;
        }

        // NEW: Final modifier methods
        bool isFinal() const { return finalInterface; }
        void setFinal(bool isFinal) { finalInterface = isFinal; }

        // MYT-545: annotations, with ClassDefinition's lookup API.
        const std::vector<std::shared_ptr<ast::nodes::annotations::AnnotationNode>>& getAnnotations() const
        {
            return annotations;
        }
        void addAnnotation(std::shared_ptr<ast::nodes::annotations::AnnotationNode> annotation)
        {
            annotations.push_back(std::move(annotation));
        }
        std::shared_ptr<ast::nodes::annotations::AnnotationNode> getAnnotation(const std::string& annotationName) const
        {
            for (const auto& a : annotations) if (a && a->getName() == annotationName) return a;
            return nullptr;
        }
        bool hasAnnotation(const std::string& annotationName) const { return getAnnotation(annotationName) != nullptr; }

        // MYT-556: the library and source file the interface came from.
        const DefinitionOrigin& getOrigin() const { return origin; }
        void setOrigin(DefinitionOrigin value) { origin = std::move(value); }

    private:
        DefinitionOrigin origin;

        // Helper method to convert UnifiedType to ValueType
        value::ValueType convertUnifiedTypeToValueType(const ::types::UnifiedTypePtr& type) const;

        // Helper methods for createLambdaImplementation
        std::string createAnonymousClassName(ast::nodes::expressions::LambdaNode* lambda) const;
        std::vector<std::pair<std::string, value::ValueType>> mapLambdaParameters(
            ast::nodes::expressions::LambdaNode* lambda,
            const MethodSignature* samMethod) const;
        std::shared_ptr<ast::nodes::expressions::LambdaInterfaceInvocationNode> createLambdaInvocationNode(
            std::shared_ptr<ast::nodes::expressions::LambdaNode> lambdaSharedPtr,
            const MethodSignature* samMethod,
            const std::vector<std::pair<std::string, value::ValueType>>& methodParams) const;
    };
}