#pragma once
#include "../../../ast/ASTNode.hpp"
#include "../../../ast/nodes/classes/InterfaceNode.hpp"
#include "../../../errors/SourceLocation.hpp"
#include "../../../environment/Environment.hpp"
#include "../../../environment/registry/ClassDefinition.hpp"
#include "../../../environment/registry/InterfaceDefinition.hpp"
#include "../../../environment/registry/MethodDefinition.hpp"
#include "../../../types/TypeSubstitutionService.hpp"
#include <memory>
#include <optional>
#include <string>
#include <vector>
#include <utility>
#include <unordered_map>
#include <unordered_set>

namespace vm::compiler::registration
{
    /**
     * Registers interfaces and validates interface implementations
     * Handles interface definition creation and method signature validation
     */
    class InterfaceRegistrar
    {
    public:
        InterfaceRegistrar(
            std::shared_ptr<environment::Environment> environment,
            ::types::TypeSubstitutionService& typeSubstitutionService
        );

        ~InterfaceRegistrar() = default;

        // Interface registration
        void registerInterfaceForBytecode(ast::nodes::classes::InterfaceNode* interfaceNode);

        // Traverse AST and register all interfaces
        void registerInterfaces(ast::ASTNode* node);

        // Interface implementation validation (InterfaceRegistrar_Implements.cpp).
        // Needs the class's parent chain linked: methods inherited from base
        // classes satisfy the interface (MYT-594), and every interface reached
        // through `extends` is checked too (MYT-595).
        void validateInterfaceImplementations(
            std::shared_ptr<runtimeTypes::klass::ClassDefinition> classDef,
            ast::ClassNode* classNode
        );

    private:
        using SubstitutionMap = std::unordered_map<std::string, std::string>;
        using ClassDefPtr = std::shared_ptr<runtimeTypes::klass::ClassDefinition>;

        // One interface the class must satisfy. `substitutions` binds the
        // interface's own type parameters, in the implementing class's scope.
        struct RequiredInterface
        {
            std::shared_ptr<runtimeTypes::klass::InterfaceDefinition> def;
            SubstitutionMap substitutions;
            std::string displayName;  // e.g. "Coll<T>"
            std::string viaName;      // the direct `implements` entry; empty when direct
        };

        // The method that provides an interface method: the class's own, or the
        // nearest ancestor's. `classScope` maps the declaring class's type
        // parameters into the implementing class's scope (empty when own).
        struct ImplementingMethod
        {
            std::shared_ptr<runtimeTypes::klass::MethodDefinition> method;
            ClassDefPtr declaringClass;
            SubstitutionMap classScope;
            bool inherited = false;
        };

        std::shared_ptr<environment::Environment> environment;
        // MYT-598: the declaration that registered each interface name, as
        // ClassRegistrar keeps for classes. The same node seen again is a
        // diamond import; a different node with the name is a redefinition.
        std::unordered_map<std::string, ast::nodes::classes::InterfaceNode*> firstInterfaceNodeByName;
        ::types::TypeSubstitutionService& typeSubstitutionService;

        // Implements-check helpers (InterfaceRegistrar_Implements.cpp)
        RequiredInterface resolveImplementsEntry(
            const std::string& entry,
            const ast::SourceLocation& classLocation
        ) const;
        void appendParentInterfaces(
            const RequiredInterface& node,
            std::vector<RequiredInterface>& out,
            std::unordered_set<std::string>& seen,
            int depth
        ) const;
        // MYT-581: by name plus parameter count (without `this`), most-derived
        // declaring class first. `std::nullopt` arity = by name only, first
        // overload (used to word the error when no overload has the arity).
        ImplementingMethod findImplementingMethod(
            const ClassDefPtr& classDef,
            const std::string& methodName,
            std::optional<size_t> arity
        ) const;
        // MYT-581: same-name methods of one interface must differ in arity.
        void rejectSameArityOverloads(ast::nodes::classes::InterfaceNode* interfaceNode,
                                      const runtimeTypes::klass::InterfaceDefinition& interfaceDef) const;
        void validateRequiredMethods(
            const ClassDefPtr& classDef,
            ast::ClassNode* classNode,
            const RequiredInterface& required
        ) const;
        void validateRequiredMethod(
            const ClassDefPtr& classDef,
            ast::ClassNode* classNode,
            const RequiredInterface& required,
            const runtimeTypes::klass::MethodSignature& signature
        ) const;
        void validateReturnType(
            const ClassDefPtr& classDef,
            const RequiredInterface& required,
            const runtimeTypes::klass::MethodSignature& signature,
            const ImplementingMethod& impl,
            const std::string& suffix,
            const ast::SourceLocation& location
        ) const;
        void validateParameters(
            const ClassDefPtr& classDef,
            const RequiredInterface& required,
            const runtimeTypes::klass::MethodSignature& signature,
            const ImplementingMethod& impl,
            const std::string& suffix,
            const ast::SourceLocation& location
        ) const;
        std::string toClassScope(const ImplementingMethod& impl, const std::string& typeName) const;

        // The definition an interface declaration stands for (not registered).
        std::shared_ptr<runtimeTypes::klass::InterfaceDefinition> describeInterface(
            ast::nodes::classes::InterfaceNode* interfaceNode) const;
        // MYT-598: a second declaration that repeats the first exactly.
        bool sameShape(const runtimeTypes::klass::InterfaceDefinition& first,
                       const runtimeTypes::klass::InterfaceDefinition& second) const;

        // Helper methods
        std::pair<std::string, std::vector<std::string>> parseGenericInterfaceName(
            const std::string& interfaceName
        ) const;

        std::string resolveGenericType(
            const std::string& typeName,
            const std::unordered_map<std::string, std::string>& substitutions
        ) const;
    };
}
