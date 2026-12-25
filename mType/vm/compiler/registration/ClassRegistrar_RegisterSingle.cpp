#include "ClassRegistrar.hpp"
#include "AnnotationRetention.hpp"
#include "MemberLinkName.hpp"
#include "../../MethodSignature.hpp"
#include "../analysis/ComputingMembers.hpp"
#include "../analysis/ValueThisMutation.hpp"
#include "../../../ast/nodes/classes/MethodNode.hpp"
#include "../../../ast/nodes/classes/ConstructorNode.hpp"
#include "../../../ast/nodes/classes/FieldNode.hpp"
#include "../../../errors/DuplicateDeclarationException.hpp"
#include "../../../errors/DuplicateSignatureException.hpp"
#include "../../../errors/TypeException.hpp"
#include "../../../types/TypeConversionUtils.hpp"
#include "../../../types/TypeConversionBridge.hpp"
#include "../../../environment/registry/ClassDefinition.hpp"
#include "../../../environment/registry/MethodDefinition.hpp"
#include "../../../environment/registry/SignatureUtils.hpp"
#include "../../../environment/registry/ConstructorDefinition.hpp"
#include "../../../environment/registry/FieldDefinition.hpp"
#include "../../../environment/registry/TypeDeclarationClash.hpp"
#include "../../../environment/registry/TypeKindClash.hpp"
#include "../../bytecode/DeclarationShape.hpp"
#include <algorithm>
#include <stdexcept>

namespace vm::compiler::registration
{
    namespace
    {
        // The main program's, declared in the class name's file.
        runtimeTypes::klass::DefinitionOrigin originOf(const ast::ClassNode& classNode,
                                                       const bytecode::BytecodeProgram::ClassMetadata& metadata)
        {
            using runtimeTypes::klass::DefinitionOrigin;
            return DefinitionOrigin{std::string(), DefinitionOrigin::normalizePath(classNode.getLocation().getFilename()),
                                    bytecode::DeclarationShape::of(metadata), metadata.codeFingerprint};
        }
    }

    void ClassRegistrar::registerSingleClass(ast::ClassNode* classNode)
    {
        std::string className = classNode->getClassName();

        // Diamond-import vs redefinition: same physical node seen twice is
        // legitimate (A imports B, A imports C, both import D); a different
        // node with the same name is a real redefinition, also when it is an
        // interface (MYT-718): each use of the name would pick one of the two.
        if (const auto* first = typeDeclarations.find(className))
        {
            if (first->node == classNode) {
                return;
            }
            throw errors::DuplicateDeclarationException(
                "class",
                className,
                first->location,
                classNode->getLocation(),
                first->kind
            );
        }

        // Object is pre-registered without an entry in typeDeclarations, and so
        // are the classes of linked libraries: a class of the program must be
        // the same one (MYT-718), as a standard library class both use is.
        if (const auto registered = environment->findClass(className)) {
            compareWithLibraryClass(classNode);
            if (!registered->getOrigin().library.empty()) recordLibraryClass(classNode);
            return;
        }

        // A linked library's interface (MYT-718): both would answer to the name.
        if (const auto clash = environment::registry::TypeKindClash::withLibrary(
                *environment, className, environment::registry::TypeKindClash::Kind::Class)) {
            throw errors::TypeException(*clash, classNode->getLocation());
        }

        typeDeclarations.add(className, { "class", classNode, classNode->getLocation() });

        auto classRegistry = environment->getClassRegistry();
        if (!classRegistry) {
            throw std::runtime_error("Class registry not available");
        }

        auto classDef = std::make_shared<runtimeTypes::klass::ClassDefinition>(className);
        classDef->setGenericParameters(classNode->getGenericParameters());
        classDef->setFinal(classNode->isFinal());
        classDef->setAbstract(classNode->isAbstract());
        classDef->setValueClass(classNode->isValueClass());
        classDef->setVisibility(classNode->getVisibility());  // MYT-545

        for (const auto& annotation : classNode->getAnnotations()) {
            if (!annotation) continue;
            if (!shouldRetainAnnotation(*annotation, environment)) continue;
            classDef->addAnnotation(annotation);
        }

        if (classNode->hasParentClass()) {
            // Parser validates classes-extending-interfaces at parse time
            // (ClassDeclarationParser.cpp:92-98), so no check here.
            classDef->setParentClassName(classNode->getParentClassName());
        }
        else if (className != "Object") {
            classDef->setParentClassName("Object");
        }

        for (const auto& interfaceName : classNode->getImplementedInterfaces()) {
            classDef->addImplementedInterface(interfaceName);
        }

        registerSingleClassConstructors(classNode, classDef);
        registerSingleClassMethods(classNode, className, classDef);
        registerSingleClassFields(classNode, classDef);
        if (classNode->isValueClass()) {
            analysis::ComputingMembers::mark(*classNode, *classDef, *environment);
        }

        const auto classMetadata = extractClassMetadata(classNode);
        classDef->setOrigin(originOf(*classNode, classMetadata));  // MYT-556
        classRegistry->registerClass(className, classDef);

        // MYT-594: the implements-check needs the linked parent chain, so it
        // runs after linking (ClassRegistrar::validateInheritedContracts).

        registerStaticMethodFunctions(*classNode);
        program.registerClass(classMetadata);
    }

    void ClassRegistrar::compareWithLibraryClass(ast::ClassNode* classNode)
    {
        const std::string& className = classNode->getClassName();
        const auto origin = originOf(*classNode, extractClassMetadata(classNode));
        const auto clash = environment::registry::TypeDeclarationClash::ofClass(*environment, className, origin);
        if (clash) throw errors::TypeException(*clash, classNode->getLocation());
        libraryCodeDifferences.compare(*environment, className, origin, classNode->getLocation());
    }

    void ClassRegistrar::recordLibraryClass(ast::ClassNode* classNode)
    {
        const auto& recorded = program.getClasses();
        const bool known = std::any_of(recorded.begin(), recorded.end(), [&](const auto& metadata) {
            return metadata.name == classNode->getClassName();
        });
        if (!known) program.registerClass(extractClassMetadata(classNode));
    }

    void ClassRegistrar::registerSingleClassConstructors(
        ast::ClassNode* classNode,
        std::shared_ptr<runtimeTypes::klass::ClassDefinition> classDef)
    {
        if (classNode->getConstructors().empty()) {
            std::vector<std::pair<std::string, value::ParameterType>> emptyParams;
            auto defaultCtor = std::make_shared<runtimeTypes::klass::ConstructorDefinition>(
                emptyParams,
                nullptr
            );
            defaultCtor->setLinkName(MemberLinkName::constructor(emptyParams, classNode->getClassName()));  // MYT-545
            classDef->addConstructor(defaultCtor);
            return;
        }

        for (const auto& constructor : classNode->getConstructors()) {
            auto* ctorNode = dynamic_cast<ast::nodes::classes::ConstructorNode*>(constructor.get());
            if (!ctorNode) continue;

            auto ctorDef = std::make_shared<runtimeTypes::klass::ConstructorDefinition>(
                ctorNode->getParametersWithTypes(),
                ctorNode->getBody(),
                ctorNode->getAccessModifier()
            );
            ctorDef->setLinkName(MemberLinkName::constructor(  // MYT-545
                ctorNode->getParametersWithTypes(), classNode->getClassName()));

            // MYT-108: copy ctor annotations (drop SOURCE-retention per MYT-109).
            for (const auto& annotation : ctorNode->getAnnotations()) {
                if (!annotation) continue;
                if (!shouldRetainAnnotation(*annotation, environment)) continue;
                ctorDef->addAnnotation(annotation);
            }

            // MYT-110: per-parameter annotations (with retention filter); ctor
            // params are 1:1 between AST and runtime (no implicit `this`).
            const auto& astParamAnnots = ctorNode->getParameterAnnotations();
            std::vector<std::vector<std::shared_ptr<ast::nodes::annotations::AnnotationNode>>> filtered;
            filtered.reserve(astParamAnnots.size());
            for (const auto& perParam : astParamAnnots)
            {
                std::vector<std::shared_ptr<ast::nodes::annotations::AnnotationNode>> kept;
                for (const auto& a : perParam)
                {
                    if (!a) continue;
                    if (!shouldRetainAnnotation(*a, environment)) continue;
                    kept.push_back(a);
                }
                filtered.push_back(std::move(kept));
            }
            ctorDef->setParameterAnnotations(std::move(filtered));

            classDef->addConstructor(ctorDef);
        }
    }

    value::ParameterType ClassRegistrar::resolveMethodParameterType(
        const std::string& className,
        const ast::GenericType* genericType) const
    {
        if (!genericType) {
            return value::ParameterType(value::ValueType::VOID);
        }

        // Generic-parameter slot can mean: actual type param (T), a class or
        // interface name, a parameterized form (Container<Int>), or an array.
        // Use toString() to preserve generic args.
        if (genericType->isGenericParameter()) {
            std::string typeName = genericType->toString();

            // MYT-282: array params carry ARRAY tag + precise form ("int[]",
            // "Animal[][]"). Before the class lookup: `List<Int>[]` starts with
            // the name of an interface, and is an array of them.
            if (::types::TypeConversionUtils::hasArraySuffix(typeName)) {
                return value::ParameterType::forArray(typeName);
            }

            std::string baseTypeName = typeName;
            size_t anglePos = typeName.find('<');
            if (anglePos != std::string::npos) {
                baseTypeName = typeName.substr(0, anglePos);
            }

            // Self-reference (e.g., String::equals(String other)) — bind to the
            // class being registered without consulting the registry.
            if (baseTypeName == className) {
                return value::ParameterType::forClass(typeName);
            }

            auto classRegistry = environment->getClassRegistry();
            auto interfaceRegistry = environment->getInterfaceRegistry();

            bool isClass = classRegistry && classRegistry->findClass(baseTypeName);
            bool isInterface = interfaceRegistry && interfaceRegistry->findInterface(baseTypeName);

            if (isClass) {
                return value::ParameterType::forClass(typeName);
            }
            if (isInterface) {
                return value::ParameterType::forInterface(typeName);
            }

            return value::ParameterType::forClass(typeName);
        }

        return value::ParameterType(genericType->getConcreteType());
    }

    void ClassRegistrar::registerSingleClassMethods(
        ast::ClassNode* classNode,
        const std::string& className,
        std::shared_ptr<runtimeTypes::klass::ClassDefinition> classDef)
    {
        // MYT-631: the methods of a value class that change `this`. Kept for
        // the class metadata (methodsChangingThis), so a compiled library
        // says the same as this registration.
        std::unordered_set<const ast::MethodNode*> mutating;
        if (classNode->isValueClass()) {
            mutating = analysis::ValueThisMutation::mutatingMethods(*classNode, *environment);
            methodsChangingThis.insert(mutating.begin(), mutating.end());
        }

        for (const auto& method : classNode->getMethods()) {
            auto* methodNode = dynamic_cast<ast::nodes::classes::MethodNode*>(method.get());
            if (!methodNode) continue;

            std::vector<std::pair<std::string, value::ParameterType>> params;

            if (!methodNode->getIsStatic()) {
                params.emplace_back("this", value::ParameterType::forClass(className));
            }

            for (const auto& [name, genericType] : methodNode->getGenericParameters()) {
                params.emplace_back(name, resolveMethodParameterType(className, genericType.get()));
            }

            auto methodDef = std::make_shared<runtimeTypes::klass::MethodDefinition>(
                methodNode->getName(),
                methodNode->getReturnType(),
                params,
                methodNode->getBody(),
                methodNode->getIsStatic(),
                methodNode->getAccessModifier()
            );

            methodDef->setSourceLocation(methodNode->getLocation());
            methodDef->setMutatesThis(mutating.count(methodNode) > 0);
            methodDef->setLinkName(MemberLinkName::method(*methodNode, className));  // MYT-545

            if (methodNode->getGenericReturnType()) {
                methodDef->setUnifiedReturnType(
                    ::types::TypeConversionBridge::toUnifiedType(methodNode->getGenericReturnType()));
                // MYT-608: keep the declared `?` for read-side null checks.
                methodDef->setReturnNullable(methodNode->getGenericReturnType()->isNullable());
            }
            {
                std::vector<std::pair<std::string, ::types::UnifiedTypePtr>> convertedParams;
                std::vector<bool> paramNullable;  // MYT-596: the declared `?`
                for (const auto& [pName, genType] : methodNode->getGenericParameters()) {
                    convertedParams.emplace_back(pName,
                        ::types::TypeConversionBridge::toUnifiedType(genType));
                    paramNullable.push_back(genType && genType->isNullable());
                }
                methodDef->setUnifiedParameters(convertedParams);
                methodDef->setParameterNullable(std::move(paramNullable));
            }
            methodDef->setGenericTypeParameters(methodNode->getGenericTypeParameters());

            methodDef->setAbstract(methodNode->isAbstract());
            methodDef->setFinal(methodNode->isFinal());

            // MYT-113: propagate async flag so VM::invokeMethod takes the
            // Promise-returning interop path for async targets.
            methodDef->setIsAsync(methodNode->getIsAsync());

            // MYT-274: propagate synthetic flag so reflection filters
            // compiler-generated hashCode/equals out of getDeclaredMethods().
            methodDef->setSynthetic(methodNode->isSynthetic());
            methodDef->setGenerated(methodNode->isGenerated());

            for (const auto& annotation : methodNode->getAnnotations()) {
                if (!annotation) continue;
                if (!shouldRetainAnnotation(*annotation, environment)) continue;
                methodDef->addAnnotation(annotation);
            }

            // MYT-110: per-parameter annotations. Instance methods get an
            // implicit `this` slot at runtime-param 0 with no AST annotations.
            {
                const auto& astParamAnnots = methodNode->getParameterAnnotations();
                std::vector<std::vector<std::shared_ptr<ast::nodes::annotations::AnnotationNode>>> filtered;
                const size_t runtimeParamCount = methodDef->getParameters().size();
                filtered.reserve(runtimeParamCount);
                const bool hasThis = !methodNode->getIsStatic();
                if (hasThis)
                {
                    filtered.push_back({});
                }
                for (const auto& perParam : astParamAnnots)
                {
                    std::vector<std::shared_ptr<ast::nodes::annotations::AnnotationNode>> kept;
                    for (const auto& a : perParam)
                    {
                        if (!a) continue;
                        if (!shouldRetainAnnotation(*a, environment)) continue;
                        kept.push_back(a);
                    }
                    filtered.push_back(std::move(kept));
                }
                methodDef->setParameterAnnotations(std::move(filtered));
            }

            if (methodNode->getIsStatic()) {
                auto existingMethod = classDef->findStaticMethodBySignature(
                    methodNode->getName(),
                    methodDef->getParameters()
                );
                if (existingMethod) {
                    throw errors::DuplicateSignatureException(
                        "static method",
                        methodNode->getName(),
                        runtimeTypes::klass::SignatureUtils::generateTypeSignature(methodDef->getParameters()),
                        existingMethod->getSourceLocation(),
                        methodNode->getLocation()
                    );
                }
                classDef->addStaticMethod(methodNode->getName(), methodDef);
            } else {
                auto existingMethod = classDef->findInstanceMethodBySignature(
                    methodNode->getName(),
                    methodDef->getParameters()
                );
                if (existingMethod) {
                    auto paramsWithoutThis = methodDef->getParameters();
                    if (!paramsWithoutThis.empty() && paramsWithoutThis[0].first == "this") {
                        paramsWithoutThis.erase(paramsWithoutThis.begin());
                    }

                    throw errors::DuplicateSignatureException(
                        "method",
                        methodNode->getName(),
                        runtimeTypes::klass::SignatureUtils::generateTypeSignature(paramsWithoutThis),
                        existingMethod->getSourceLocation(),
                        methodNode->getLocation()
                    );
                }
                classDef->addMethod(methodDef);
            }
        }
    }

    void ClassRegistrar::registerSingleClassFields(
        ast::ClassNode* classNode,
        std::shared_ptr<runtimeTypes::klass::ClassDefinition> classDef)
    {
        for (const auto& field : classNode->getFields()) {
            auto* fieldNode = dynamic_cast<ast::nodes::classes::FieldNode*>(field.get());
            if (!fieldNode) continue;

            value::Value defaultValue;
            if (fieldNode->getIsStatic())
            {
                value::ValueType fieldType = fieldNode->getType();
                switch (fieldType)
                {
                case value::ValueType::INT:    defaultValue = 0; break;
                case value::ValueType::FLOAT:  defaultValue = 0.0; break;
                case value::ValueType::STRING: defaultValue = std::string(""); break;
                case value::ValueType::BOOL:   defaultValue = false; break;
                default:                       defaultValue = nullptr; break;
                }
            }
            else
            {
                // Instance fields use monostate sentinel; ObjectInstanceHelper
                // applies the proper type default at allocation time.
                defaultValue = std::monostate{};
            }

            auto fieldDef = std::make_shared<runtimeTypes::klass::FieldDefinition>(
                fieldNode->getName(),
                fieldNode->getType(),
                ::types::TypeConversionBridge::toUnifiedType(fieldNode->getGenericType()),
                defaultValue,
                fieldNode->getIsStatic(),
                fieldNode->getIsFinal(),
                fieldNode->getAccessModifier()
            );

            // MYT-604: TypeConversionBridge drops the declared `?` (turning it
            // on there would also enable read-side field null safety, MYT-596),
            // so the field write check gets it from here.
            if (const auto& genericType = fieldNode->getGenericType())
            {
                fieldDef->setDeclaredNullability(genericType->isNullable()
                    ? runtimeTypes::klass::FieldNullability::Nullable
                    : runtimeTypes::klass::FieldNullability::NonNull);
            }

            // MYT-108: field annotations (drop SOURCE-retention per MYT-109).
            for (const auto& annotation : fieldNode->getAnnotations()) {
                if (!annotation) continue;
                if (!shouldRetainAnnotation(*annotation, environment)) continue;
                fieldDef->addAnnotation(annotation);
            }

            if (fieldNode->getIsStatic()) {
                classDef->addStaticField(fieldNode->getName(), fieldDef);
            } else {
                classDef->addInstanceField(fieldNode->getName(), fieldDef);
            }
        }
    }
}
