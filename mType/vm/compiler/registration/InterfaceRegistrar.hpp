#pragma once
#include "../../../ast/ASTNode.hpp"
#include "../../../ast/nodes/classes/InterfaceNode.hpp"
#include "../../../errors/SourceLocation.hpp"
#include "../../../environment/Environment.hpp"
#include "../../../environment/registry/ClassDefinition.hpp"
#include "../../../environment/registry/InterfaceDefinition.hpp"
#include "../../../environment/registry/MethodDefinition.hpp"
#include "../../../types/TypeSubstitutionService.hpp"
#include "TypeDeclarations.hpp"
#include <functional>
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
            ::types::TypeSubstitutionService& typeSubstitutionService,
            TypeDeclarations& typeDeclarations
        );

        ~InterfaceRegistrar() = default;

        // Interface registration
        void registerInterfaceForBytecode(ast::nodes::classes::InterfaceNode* interfaceNode);

        // Traverse AST and register all interfaces
        void registerInterfaces(ast::ASTNode* node);

        // MYT-651: `@Throw` on an interface method names exception classes,
        // which register after interfaces: checked once classes are in, as
        // FunctionRegistrar::validateThrowAnnotations does for functions.
        void validateThrowAnnotations(ast::ASTNode* node) const;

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

        // MYT-630: the two methods' own type parameters are matched by
        // position, so `<A> m(A x)` implements `<T> m(T x)`.
        // `interfaceCompared` substitutes the interface's class parameters
        // and renames its method parameters to placeholders in one pass;
        // `implCompared` renames the implementation's method parameters to
        // the same placeholders. Renaming the implementation's names to the
        // interface's instead would accept `<A> m(T x)` where T is the
        // class's own parameter. `interfaceShown` is the interface's side in
        // the implementation's names, for messages. A method loaded from
        // metadata (names unknown) is compared by name, as before.
        struct TypeParameterMatch
        {
            SubstitutionMap interfaceCompared;
            SubstitutionMap implCompared;
            SubstitutionMap interfaceShown;
        };

        std::shared_ptr<environment::Environment> environment;
        ::types::TypeSubstitutionService& typeSubstitutionService;
        TypeDeclarations& typeDeclarations;  // MYT-598, shared with ClassRegistrar

        // Implements-check helpers (InterfaceRegistrar_Implements.cpp)
        RequiredInterface resolveImplementsEntry(
            const std::string& entry,
            const ast::SourceLocation& classLocation
        ) const;
        void appendParentInterfaces(
            const RequiredInterface& node,
            std::vector<RequiredInterface>& out,
            std::unordered_set<std::string>& seen,
            size_t depth
        ) const;
        // Whether a method, whose class's type parameters are bound so in the
        // scope of the checked class, is the one looked for.
        using Fits = std::function<bool(const runtimeTypes::klass::MethodDefinition&, const SubstitutionMap&)>;
        // The overload of the nearest class that fits.
        ImplementingMethod findImplementingMethod(
            const ClassDefPtr& classDef,
            const std::string& methodName,
            const Fits& fits
        ) const;
        // MYT-750: the overload with the parameter types the interface asks
        // for. Without one, the first with as many parameters (MYT-581), whose
        // types the error then shows.
        ImplementingMethod implementingMethod(
            const ClassDefPtr& classDef,
            const RequiredInterface& required,
            const runtimeTypes::klass::MethodSignature& signature
        ) const;
        // MYT-740: a method's own type parameter may not be named like one of
        // the interface, as in a class.
        static void rejectShadowingTypeParameters(ast::nodes::classes::InterfaceNode* interfaceNode);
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
        // MYT-630 (InterfaceRegistrar_TypeParameters.cpp): throws when the
        // two methods declare a different number of type parameters.
        TypeParameterMatch matchTypeParameters(
            const ClassDefPtr& classDef,
            const RequiredInterface& required,
            const runtimeTypes::klass::MethodSignature& signature,
            const ImplementingMethod& impl,
            const std::string& suffix,
            const ast::SourceLocation& location
        ) const;
        void validateReturnType(
            const ClassDefPtr& classDef,
            const RequiredInterface& required,
            const runtimeTypes::klass::MethodSignature& signature,
            const ImplementingMethod& impl,
            const TypeParameterMatch& match,
            const std::string& suffix,
            const ast::SourceLocation& location
        ) const;
        void validateParameters(
            const ClassDefPtr& classDef,
            const RequiredInterface& required,
            const runtimeTypes::klass::MethodSignature& signature,
            const ImplementingMethod& impl,
            const TypeParameterMatch& match,
            const std::string& suffix,
            const ast::SourceLocation& location
        ) const;
        // The interface's type text as compared (`compared`) and as shown.
        std::string interfaceTypeCompared(const std::string& typeText, const TypeParameterMatch& match) const;
        std::string interfaceTypeShown(const std::string& typeText, const TypeParameterMatch& match) const;
        std::string implTypeCompared(const ImplementingMethod& impl, const std::string& typeText,
                                     const TypeParameterMatch& match) const;
        std::string toClassScope(const ImplementingMethod& impl, const std::string& typeName) const;

        // The definition an interface declaration stands for (not registered).
        std::shared_ptr<runtimeTypes::klass::InterfaceDefinition> describeInterface(
            ast::nodes::classes::InterfaceNode* interfaceNode) const;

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
