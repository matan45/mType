#include "InterfaceRegistrar.hpp"
#include "AnnotationRetention.hpp"
#include "../../../validation/AnnotationValidator.hpp"
#include <cstddef>
#include "../../../ast/nodes/functions/FunctionNode.hpp"
#include "../../../ast/nodes/statements/ProgramNode.hpp"
#include "../../../ast/nodes/statements/BlockNode.hpp"
#include "../../../ast/nodes/statements/ImportNode.hpp"
#include "../../../ast/nodes/classes/ClassNode.hpp"
#include "../../../ast/nodes/classes/MethodNode.hpp"
#include "../../../errors/TypeException.hpp"
#include "../../../errors/RuntimeException.hpp"
#include "../../../errors/InheritanceException.hpp"
#include "../../../errors/DuplicateDeclarationException.hpp"
#include "../../../types/TypeConversionUtils.hpp"
#include "../../../environment/registry/InterfaceDefinition.hpp"
#include "../../../types/TypeConversionBridge.hpp"
#include <stdexcept>
#include <algorithm>

namespace vm::compiler::registration
{
    InterfaceRegistrar::InterfaceRegistrar(
        std::shared_ptr<environment::Environment> environment,
        ::types::TypeSubstitutionService& typeSubstitutionService,
        TypeDeclarations& typeDeclarations
    )
        : environment(environment)
        , typeSubstitutionService(typeSubstitutionService)
        , typeDeclarations(typeDeclarations)
    {
    }

    void InterfaceRegistrar::registerInterfaceForBytecode(ast::nodes::classes::InterfaceNode* interfaceNode)
    {
        if (!interfaceNode) return;

        std::string interfaceName = interfaceNode->getName();

        // Check if interface already registered
        auto interfaceRegistry = environment->getInterfaceRegistry();
        if (!interfaceRegistry) {
            throw std::runtime_error("Interface registry not available");
        }

        // MYT-598: diamond import vs redefinition, as for classes
        // (ClassRegistrar::registerSingleClass). The same node seen twice is
        // legitimate (A imports B and C, both import D). A different node
        // with the same name is a second declaration: it used to be skipped
        // silently, so a script's own `interface Comparable` was ignored in
        // favour of an imported one and its classes were checked against the
        // wrong interface. A second declaration that says exactly what the
        // first says changes nothing and stays accepted: many scripts declare
        // their own `Comparable<T>` and also import a primitive, which
        // imports the standard library's.
        if (const auto* first = typeDeclarations.find(interfaceName)) {
            if (first->node == interfaceNode) {
                return;
            }
            auto registered = interfaceRegistry->findInterface(interfaceName);
            if (registered && sameShape(*registered, *describeInterface(interfaceNode))) {
                return;
            }
            throw errors::DuplicateDeclarationException(
                "interface",
                interfaceName,
                first->location,
                interfaceNode->getLocation(),
                first->kind
            );
        }

        // An interface registered without a declaration node (loaded from
        // compiled metadata) keeps the silent skip, as built-in classes do.
        if (interfaceRegistry->hasInterface(interfaceName)) {
            return;
        }
        typeDeclarations.add(interfaceName, { "interface", interfaceNode, interfaceNode->getLocation() });

        // Validate generic parameter count (limit to 20)
        const auto& genericParams = interfaceNode->getGenericParameters();
        if (genericParams.size() > 20) {
            throw errors::TypeException(
                "Interface '" + interfaceName + "' has " + std::to_string(genericParams.size()) +
                " generic parameters, but the maximum allowed is 20",
                interfaceNode->getLocation()
            );
        }

        // Get extended interfaces
        const auto& extendedInterfaces = interfaceNode->getExtendedInterfaces();

        // Note: Parser already validates interface inheritance constraints at parse time:
        // - Interface cannot extend class (InterfaceParser.cpp:130-136)
        // - Cannot extend final interface (InterfaceParser.cpp:139-144)
        // - Circular interface inheritance (InterfaceParser.cpp:147-160)
        // This leaves only parent existence validation for cross-file imports

        // Validate that parent interfaces exist (needed for cross-file imports)
        for (const auto& parentInterface : extendedInterfaces) {
            // Extract base parent name from generic type
            std::string baseParentName = parentInterface;
            size_t genericStart = parentInterface.find('<');
            if (genericStart != std::string::npos) {
                baseParentName = parentInterface.substr(0, genericStart);
            }

            // Validate that parent interface exists
            if (!interfaceRegistry->hasInterface(baseParentName)) {
                throw errors::TypeException(
                    "Interface '" + interfaceName + "' extends undefined interface '" + parentInterface + "'",
                    interfaceNode->getLocation()
                );
            }
        }

        auto interfaceDef = describeInterface(interfaceNode);
        // MYT-556: the main program's, declared in the interface name's file.
        interfaceDef->setOrigin(runtimeTypes::klass::DefinitionOrigin{
            std::string(),
            runtimeTypes::klass::DefinitionOrigin::normalizePath(interfaceNode->getLocation().getFilename())});
        rejectSameArityOverloads(interfaceNode, *interfaceDef);
        ::validation::AnnotationValidator::validateInterfaceAnnotations(*interfaceDef, environment);  // MYT-545

        // Register interface FIRST (needed for hierarchy validation)
        interfaceRegistry->registerInterface(interfaceName, interfaceDef);

        // Validate interface hierarchy (prevent circular inheritance)
        if (!interfaceRegistry->validateInterfaceHierarchy(interfaceName)) {
            // Unregister the interface since validation failed
            interfaceRegistry->removeInterface(interfaceName);
            throw errors::RuntimeException(
                "Circular interface inheritance detected for interface '" + interfaceName + "'",
                interfaceNode->getLocation()
            );
        }
    }

    std::shared_ptr<runtimeTypes::klass::InterfaceDefinition> InterfaceRegistrar::describeInterface(
        ast::nodes::classes::InterfaceNode* interfaceNode) const
    {
        const std::string interfaceName = interfaceNode->getName();
        const auto& genericParams = interfaceNode->getGenericParameters();
        const auto& extendedInterfaces = interfaceNode->getExtendedInterfaces();

        // Create interface definition with generics and extended interfaces
        auto interfaceDef = std::make_shared<runtimeTypes::klass::InterfaceDefinition>(
            interfaceName,
            genericParams,
            extendedInterfaces
        );

        // Set final modifier
        interfaceDef->setFinal(interfaceNode->isFinal());

        // MYT-545: retained annotations (SOURCE retention dropped, as for classes).
        for (const auto& annotation : interfaceNode->getAnnotations()) {
            if (annotation && shouldRetainAnnotation(*annotation, environment)) {
                interfaceDef->addAnnotation(annotation);
            }
        }

        // Add method signatures
        for (const auto& method : interfaceNode->getMethods()) {
            if (auto* functionNode = dynamic_cast<ast::FunctionNode*>(method.get())) {
                runtimeTypes::klass::MethodSignature signature;
                signature.name = functionNode->getName();

                // Handle return type — convert AST GenericType to UnifiedType at the boundary
                if (functionNode->getGenericReturnType()) {
                    signature.returnType = ::types::TypeConversionBridge::toUnifiedType(
                        functionNode->getGenericReturnType());
                    // MYT-608: keep the declared `?` for read-side null checks.
                    signature.returnNullable = functionNode->getGenericReturnType()->isNullable();
                } else {
                    signature.returnType = ::types::UnifiedType::classType(
                        ::types::TypeConversionUtils::getTypeDisplayName(functionNode->getReturnType()));
                }

                // Handle parameters — convert AST GenericType to UnifiedType at the boundary
                const auto& genericParamPairs = functionNode->getGenericParameters();
                for (const auto& [paramName, paramType] : genericParamPairs) {
                    if (paramType) {
                        signature.parameters.emplace_back(paramName,
                            ::types::TypeConversionBridge::toUnifiedType(paramType));
                    } else {
                        signature.parameters.emplace_back(paramName, ::types::UnifiedType::voidType());
                    }
                    // MYT-615: keep the declared `?` for call-site null checks.
                    signature.parameterNullable.push_back(paramType && paramType->isNullable());
                }

                // Add generic parameters if any
                signature.genericParameters = functionNode->getGenericTypeParameters();

                // MYT-651: async, and the retained method and parameter
                // annotations (the AST's nodes, shared, so the defaults that
                // validation fills in reach the metadata), as for class methods.
                signature.isAsync = functionNode->getIsAsync();
                for (const auto& annotation : functionNode->getAnnotations()) {
                    if (annotation && shouldRetainAnnotation(*annotation, environment)) {
                        signature.annotations.push_back(annotation);
                    }
                }
                signature.parameterAnnotations.resize(signature.parameters.size());
                for (size_t i = 0; i < signature.parameters.size(); ++i) {
                    for (const auto& annotation : functionNode->getParameterAnnotations(i)) {
                        if (annotation && shouldRetainAnnotation(*annotation, environment)) {
                            signature.parameterAnnotations[i].push_back(annotation);
                        }
                    }
                }

                interfaceDef->addMethodSignature(signature);
            }
        }
        return interfaceDef;
    }

    // MYT-581: an interface may overload a method name by parameter count only.
    // Two signatures with the same name and count are ambiguous at a call
    // site (and a lambda argument has no type until one is chosen), so they
    // are rejected here, at the second declaration.
    void InterfaceRegistrar::rejectSameArityOverloads(
        ast::nodes::classes::InterfaceNode* interfaceNode,
        const runtimeTypes::klass::InterfaceDefinition& interfaceDef) const
    {
        const auto& signatures = interfaceDef.getMethodSignatures();
        for (size_t i = 1; i < signatures.size(); ++i) {
            const auto* first = interfaceDef.findMethod(signatures[i].name, signatures[i].parameters.size());
            if (first == &signatures[i]) continue;
            ast::SourceLocation location = interfaceNode->getLocation();
            size_t seen = 0;
            for (const auto& method : interfaceNode->getMethods()) {
                auto* functionNode = dynamic_cast<ast::FunctionNode*>(method.get());
                if (functionNode && seen++ == i) {
                    location = functionNode->getLocation();
                    break;
                }
            }
            throw errors::TypeException(
                "Interface '" + interfaceDef.getName() + "' declares method '" + signatures[i].name +
                "' twice with " + std::to_string(signatures[i].parameters.size()) +
                " parameters; overloads of an interface method must differ in parameter count",
                location
            );
        }
    }

    // MYT-598: whether a second declaration of an interface says exactly what
    // the first says: the same number of type parameters, parents and
    // modifier, and the same methods with the same types and nullability.
    // Type parameters are compared by position, parameter names not at all.
    bool InterfaceRegistrar::sameShape(const runtimeTypes::klass::InterfaceDefinition& first,
                                       const runtimeTypes::klass::InterfaceDefinition& second) const
    {
        const auto& firstParams = first.getGenericParameters();
        const auto& secondParams = second.getGenericParameters();
        if (firstParams.size() != secondParams.size() || first.isFinal() != second.isFinal() ||
            first.getExtendedInterfaces().size() != second.getExtendedInterfaces().size() ||
            first.getMethodSignatures().size() != second.getMethodSignatures().size()) {
            return false;
        }
        // The second declaration's types in the first's parameter names.
        SubstitutionMap renamed;
        for (size_t i = 0; i < secondParams.size(); ++i) {
            if (secondParams[i].name != firstParams[i].name) {
                renamed[secondParams[i].name] = firstParams[i].name;
            }
        }
        auto spelled = [](std::string text) {
            text.erase(std::remove(text.begin(), text.end(), ' '), text.end());
            return text;
        };
        auto inFirstNames = [&](const std::string& typeName, const SubstitutionMap& methodRenamed) {
            std::string resolved = renamed.empty() ? typeName : resolveGenericType(typeName, renamed);
            return spelled(methodRenamed.empty() ? resolved : resolveGenericType(resolved, methodRenamed));
        };

        for (size_t i = 0; i < first.getExtendedInterfaces().size(); ++i) {
            if (spelled(first.getExtendedInterfaces()[i]) != inFirstNames(second.getExtendedInterfaces()[i], {})) {
                return false;
            }
        }
        for (const auto& mine : first.getMethodSignatures()) {
            const auto* theirs = second.findMethod(mine.name, mine.parameters.size());
            if (!theirs || theirs->genericParameters.size() != mine.genericParameters.size() ||
                theirs->returnNullable != mine.returnNullable || theirs->isAsync != mine.isAsync) {
                return false;
            }
            SubstitutionMap methodRenamed;
            for (size_t i = 0; i < mine.genericParameters.size(); ++i) {
                if (theirs->genericParameters[i].name != mine.genericParameters[i].name) {
                    methodRenamed[theirs->genericParameters[i].name] = mine.genericParameters[i].name;
                }
            }
            auto typeText = [](const ::types::UnifiedTypePtr& type) { return type ? type->toString() : std::string(); };
            if (spelled(typeText(mine.returnType)) != inFirstNames(typeText(theirs->returnType), methodRenamed)) {
                return false;
            }
            for (size_t i = 0; i < mine.parameters.size(); ++i) {
                if (mine.isParameterNullable(i) != theirs->isParameterNullable(i) ||
                    spelled(typeText(mine.parameters[i].second)) !=
                        inFirstNames(typeText(theirs->parameters[i].second), methodRenamed)) {
                    return false;
                }
            }
        }
        return true;
    }

    std::pair<std::string, std::vector<std::string>> InterfaceRegistrar::parseGenericInterfaceName(
        const std::string& interfaceName
    ) const
    {
        return typeSubstitutionService.parseGenericTypeName(interfaceName);
    }

    std::string InterfaceRegistrar::resolveGenericType(
        const std::string& typeName,
        const std::unordered_map<std::string, std::string>& substitutions
    ) const
    {
        return typeSubstitutionService.resolveGenericType(typeName, substitutions);
    }

    void InterfaceRegistrar::registerInterfaces(ast::ASTNode* node)
    {
        if (!node) return;

        // Check if this node is an InterfaceNode
        if (auto interfaceNode = dynamic_cast<ast::nodes::classes::InterfaceNode*>(node))
        {
            registerInterfaceForBytecode(interfaceNode);
            return; // No need to traverse children
        }

        // Recursively process child nodes
        if (auto programNode = dynamic_cast<ast::ProgramNode*>(node))
        {
            for (const auto& statement : programNode->getStatements())
            {
                registerInterfaces(statement.get());
            }
        }
        else if (auto blockNode = dynamic_cast<ast::BlockNode*>(node))
        {
            for (const auto& statement : blockNode->getStatements())
            {
                registerInterfaces(statement.get());
            }
        }
        else if (auto importNode = dynamic_cast<ast::nodes::statements::ImportNode*>(node))
        {
            if (importNode->isResolved() && importNode->getImportedAST())
            {
                registerInterfaces(importNode->getImportedAST());
            }
        }
    }

    void InterfaceRegistrar::validateThrowAnnotations(ast::ASTNode* node) const
    {
        if (!node) return;

        if (auto interfaceNode = dynamic_cast<ast::nodes::classes::InterfaceNode*>(node))
        {
            for (const auto& method : interfaceNode->getMethods())
            {
                auto* functionNode = dynamic_cast<ast::FunctionNode*>(method.get());
                if (!functionNode) continue;
                if (auto throwAnnotation = functionNode->getAnnotation("Throw"))
                {
                    ::validation::AnnotationValidator::validateThrowAnnotation(
                        throwAnnotation, environment, functionNode->getLocation());
                }
            }
            return;
        }

        if (auto programNode = dynamic_cast<ast::ProgramNode*>(node))
        {
            for (const auto& statement : programNode->getStatements())
            {
                validateThrowAnnotations(statement.get());
            }
        }
        else if (auto blockNode = dynamic_cast<ast::BlockNode*>(node))
        {
            for (const auto& statement : blockNode->getStatements())
            {
                validateThrowAnnotations(statement.get());
            }
        }
        else if (auto importNode = dynamic_cast<ast::nodes::statements::ImportNode*>(node))
        {
            if (importNode->isResolved() && importNode->getImportedAST())
            {
                validateThrowAnnotations(importNode->getImportedAST());
            }
        }
    }
}
