#include "BytecodeService.hpp"
#include "LoadedAnnotations.hpp"
#include "LoadedDefinitionFacts.hpp"
#include "LoadedSourceFiles.hpp"
#include "ParentRelinker.hpp"
#include "../errors/InheritanceException.hpp"
#include "../types/RecordedType.hpp"
#include "../types/TypeConversionUtils.hpp"
#include <cstddef>
#include <optional>
#include <stdexcept>
#include "../validation/AnnotationValidator.hpp"
#include "../environment/registry/ClassDefinition.hpp"
#include "../environment/registry/MethodDefinition.hpp"
#include "../environment/registry/FieldDefinition.hpp"
#include "../environment/registry/ConstructorDefinition.hpp"
#include "../environment/registry/InterfaceDefinition.hpp"
#include "../environment/registry/InterfaceRegistry.hpp"
#include "../environment/registry/TypeDeclarationClash.hpp"
#include "../environment/registry/TypeKindClash.hpp"
#include "../vm/bytecode/DeclarationShape.hpp"
#include "../types/UnifiedType.hpp"
#include "../ast/GenericType.hpp"
#include "../ast/nodes/annotations/AnnotationNode.hpp"

namespace services
{
    namespace
    {
        using runtimeTypes::klass::DefinitionOrigin;
        using vm::bytecode::DeclarationShape;

        // The main program's (a .mtc's), declared where its code says.
        DefinitionOrigin originOf(const vm::bytecode::BytecodeProgram* program,
                                  const vm::bytecode::BytecodeProgram::ClassMetadata& metadata)
        {
            return DefinitionOrigin{std::string(),
                                    program ? LoadedSourceFiles::ofClass(*program, metadata) : std::string(),
                                    DeclarationShape::of(metadata)};
        }

        DefinitionOrigin originOf(const vm::bytecode::BytecodeProgram::InterfaceMetadata& metadata)
        {
            return DefinitionOrigin{std::string(), LoadedSourceFiles::ofInterface(metadata), DeclarationShape::of(metadata)};
        }
    }

    void BytecodeService::registerClassesFromMetadata(
        const std::vector<vm::bytecode::BytecodeProgram::ClassMetadata>& classes,
        const vm::bytecode::BytecodeProgram* program)
    {
        using namespace runtimeTypes::klass;

        auto classRegistry = environment->getClassRegistry();

        // First pass: create all ClassDefinitions (skip already registered classes).
        std::unordered_map<std::string, std::shared_ptr<ClassDefinition>> classMap;
        createClassDefinitionsFirstPass(classes, classMap, program);

        // Second pass: link parent classes and populate members.
        for (const auto& classMeta : classes)
        {
            // Hot-reload of modified scripts: drop the prior class definition
            // before re-registering, so callers see the new shape.
            if (classRegistry->findClass(classMeta.name))
            {
                classRegistry->removeItem(classMeta.name);
            }

            auto classDef = classMap[classMeta.name];
            populateClassFromMetadata(classMeta, classDef, classMap);
            classRegistry->registerClass(classMeta.name, classDef);
        }

        // MYT-719: classes that extend one replaced above.
        ParentRelinker::relink(*classRegistry);
    }

    void BytecodeService::requireNoOtherLibraryType(const vm::bytecode::BytecodeProgram& program) const
    {
        using environment::registry::TypeDeclarationClash;
        using environment::registry::TypeKindClash;
        const auto check = [](const std::optional<std::string>& clash)
        {
            if (clash) throw std::runtime_error("Symbol conflict: " + *clash);
        };
        for (const auto& classMeta : program.getClasses())
        {
            check(TypeKindClash::withLibrary(*environment, classMeta.name, TypeKindClash::Kind::Class));
            check(TypeDeclarationClash::ofClass(*environment, classMeta.name, originOf(&program, classMeta)));
        }
        for (const auto& ifaceMeta : program.getInterfaces())
        {
            check(TypeKindClash::withLibrary(*environment, ifaceMeta.name, TypeKindClash::Kind::Interface));
            check(TypeDeclarationClash::ofInterface(*environment, ifaceMeta.name, originOf(ifaceMeta)));
        }
    }

    void BytecodeService::registerDefinitions(const vm::bytecode::BytecodeProgram& program)
    {
        requireNoOtherLibraryType(program);
        registerAnnotationsFromMetadata(program.getAnnotationDeclarations());
        registerInterfacesFromMetadata(program.getInterfaces());
        registerClassesFromMetadata(program.getClasses(), &program);
    }

    void BytecodeService::completeDefinitions(const vm::bytecode::BytecodeProgram& program, MissingParent missingParent)
    {
        auto classRegistry = environment->getClassRegistry();
        LoadedDefinitionFacts::ClassMap classMap;
        for (const auto& classMeta : program.getClasses())
        {
            auto classDef = classRegistry->findClass(classMeta.name);
            if (!classDef) continue;
            if (missingParent == MissingParent::REJECT && classDef->hasParentClass() && !classDef->getParentClass())
            {
                throw errors::InheritanceException(
                    "Class '" + classMeta.name + "' extends '" + classDef->getParentClassName() +
                        "', but no loaded program or library defines '" + classDef->getParentClassName() + "'",
                    classMeta.name, classDef->getParentClassName());
            }
            classMap[classMeta.name] = classDef;
        }

        // MYT-611: with every class populated and linked.
        LoadedDefinitionFacts::restoreTrivialConstructors(program.getClasses(), classMap);

        for (const auto& classMeta : program.getClasses())
        {
            const auto it = classMap.find(classMeta.name);
            if (it == classMap.end()) continue;
            if (missingParent == MissingParent::ACCEPT)
            {
                pendingAnnotationChecks->checkOrWait(it->second, environment);
            }
            // What a missing ancestor declares cannot be checked against.
            else if (!it->second->hasUnresolvedAncestor())
            {
                ::validation::AnnotationValidator::validateClassAnnotations(it->second, environment);
            }
        }
    }

    void BytecodeService::registerAnnotationsFromMetadata(
        const std::vector<vm::bytecode::BytecodeProgram::AnnotationDeclData>& declarations)
    {
        LoadedAnnotations::registerDeclarations(*environment, declarations);
    }

    void BytecodeService::registerInterfacesFromMetadata(
        const std::vector<vm::bytecode::BytecodeProgram::InterfaceMetadata>& interfaces)
    {
        auto interfaceRegistry = environment->getInterfaceRegistry();
        if (!interfaceRegistry) return;

        for (const auto& ifaceMeta : interfaces)
        {
            if (interfaceRegistry->hasInterface(ifaceMeta.name)) continue;

            auto interfaceDef = std::make_shared<runtimeTypes::klass::InterfaceDefinition>(
                ifaceMeta.name,
                LoadedDefinitionFacts::typeParameters(ifaceMeta.genericParameters, ifaceMeta.genericParameterBounds),
                ifaceMeta.extendsInterfaces);

            interfaceDef->setFinal(ifaceMeta.isFinal);
            // MYT-556: the main program's (a .mtc's); no code records its file.
            interfaceDef->setOrigin(originOf(ifaceMeta));

            for (const auto& methodMeta : ifaceMeta.methods) {
                auto signature = LoadedDefinitionFacts::interfaceMethod(methodMeta);  // MYT-612
                LoadedAnnotations::applyInterfaceMethod(signature, methodMeta);  // MYT-651
                interfaceDef->addMethodSignature(signature);
            }
            LoadedAnnotations::applyInterface(*interfaceDef, ifaceMeta);  // MYT-545

            interfaceRegistry->registerInterface(ifaceMeta.name, interfaceDef);
        }
    }

    void BytecodeService::createClassDefinitionsFirstPass(
        const std::vector<vm::bytecode::BytecodeProgram::ClassMetadata>& classes,
        std::unordered_map<std::string, std::shared_ptr<runtimeTypes::klass::ClassDefinition>>& classMap,
        const vm::bytecode::BytecodeProgram* program)
    {
        using namespace runtimeTypes::klass;

        for (const auto& classMeta : classes)
        {
            // MYT-545: with the bounds recorded beside the names.
            auto classDef = std::make_shared<ClassDefinition>(
                classMeta.name,
                LoadedDefinitionFacts::typeParameters(classMeta.genericParameters, classMeta.genericParameterBounds));
            LoadedDefinitionFacts::applyClass(*classDef, classMeta);
            // MYT-556: the main program's, declared where its code says.
            classDef->setOrigin(originOf(program, classMeta));

            if (!classMeta.parentClassName.empty())
            {
                classDef->setParentClassName(classMeta.parentClassName);
            }
            classDef->setImplementedInterfaces(classMeta.implementedInterfaces);

            classDef->setAbstract(classMeta.isAbstract);
            classDef->setFinal(classMeta.isFinal);
            classDef->setValueClass(classMeta.isValueClass);

            LoadedAnnotations::applyClass(*classDef, classMeta);  // MYT-108

            classMap[classMeta.name] = classDef;
        }
    }

    void BytecodeService::populateClassFromMetadata(
        const vm::bytecode::BytecodeProgram::ClassMetadata& classMeta,
        std::shared_ptr<runtimeTypes::klass::ClassDefinition> classDef,
        const std::unordered_map<std::string, std::shared_ptr<runtimeTypes::klass::ClassDefinition>>& classMap)
    {
        // Link parent class — check bytecode metadata first, then fall back to
        // the environment's class registry for library classes (e.g. Exception)
        // that may have been registered separately. MYT-548: no recorded
        // parent links the implicit Object (linkParent).
        {
            auto classRegistry = environment->getClassRegistry();
            LoadedDefinitionFacts::linkParent(*classDef, classMeta.parentClassName,
                [&](const std::string& name) -> std::shared_ptr<runtimeTypes::klass::ClassDefinition> {
                    auto it = classMap.find(name);
                    if (it != classMap.end()) return it->second;
                    return classRegistry ? classRegistry->findClass(name) : nullptr;
                });
        }

        addFieldsToClass(classMeta.instanceFields, classDef, false);
        addFieldsToClass(classMeta.staticFields, classDef, true);
        addMethodsToClass(classMeta.instanceMethods, classDef, false);
        addMethodsToClass(classMeta.staticMethods, classDef, true);
        addConstructorsToClass(classMeta.constructors, classDef);
    }

    void BytecodeService::addFieldsToClass(
        const std::vector<vm::bytecode::BytecodeProgram::FieldMetadata>& fields,
        std::shared_ptr<runtimeTypes::klass::ClassDefinition> classDef,
        bool isStatic)
    {
        using namespace runtimeTypes::klass;

        for (const auto& fieldMeta : fields)
        {
            auto fieldType = ::types::RecordedType::valueType(fieldMeta.type);  // MYT-612
            auto accessMod = fieldMeta.isPrivate
                                 ? ast::AccessModifier::PRIVATE
                                 : (fieldMeta.isProtected
                                        ? ast::AccessModifier::PROTECTED
                                        : ast::AccessModifier::PUBLIC);

            // Static fields get a type-appropriate default; instance fields
            // are zeroed here and initialized in the constructor.
            value::Value defaultValue;
            if (isStatic)
            {
                switch (fieldType)
                {
                case value::ValueType::INT:
                    defaultValue = 0;
                    break;
                case value::ValueType::FLOAT:
                    defaultValue = 0.0;
                    break;
                case value::ValueType::STRING:
                    defaultValue = std::string("");
                    break;
                case value::ValueType::BOOL:
                    defaultValue = false;
                    break;
                default:
                    defaultValue = std::monostate{};
                    break;
                }
            }
            else
            {
                defaultValue = std::monostate{};
            }

            auto fieldDef = std::make_shared<FieldDefinition>(
                fieldMeta.name,
                fieldType,
                defaultValue,
                isStatic,
                fieldMeta.isFinal,
                accessMod
            );

            LoadedDefinitionFacts::applyField(*fieldDef, fieldMeta);  // MYT-611

            LoadedAnnotations::applyField(*fieldDef, fieldMeta);  // MYT-108

            if (isStatic)
            {
                classDef->addStaticField(fieldMeta.name, fieldDef);
            }
            else
            {
                classDef->addInstanceField(fieldMeta.name, fieldDef);
            }
        }
    }

    void BytecodeService::addMethodsToClass(
        const std::vector<vm::bytecode::BytecodeProgram::MethodMetadata>& methods,
        std::shared_ptr<runtimeTypes::klass::ClassDefinition> classDef,
        bool isStatic)
    {
        using namespace runtimeTypes::klass;

        for (const auto& methodMeta : methods)
        {
            // MYT-612: the recorded types, read as for a library's stubs.
            auto returnType = ::types::RecordedType::valueType(methodMeta.returnType);
            auto params = LoadedDefinitionFacts::methodParameters(methodMeta, isStatic);

            auto accessMod = methodMeta.isPrivate
                                 ? ast::AccessModifier::PRIVATE
                                 : (methodMeta.isProtected
                                        ? ast::AccessModifier::PROTECTED
                                        : ast::AccessModifier::PUBLIC);

            auto methodDef = std::make_shared<MethodDefinition>(
                methodMeta.name,
                returnType,
                params,
                nullptr,
                isStatic,
                accessMod
            );

            methodDef->setAbstract(methodMeta.isAbstract);
            methodDef->setFinal(methodMeta.isFinal);
            LoadedDefinitionFacts::applyMethod(*methodDef, methodMeta);  // MYT-611

            if (methodMeta.isAbstract) {
                classDef->addAbstractMethod(methodMeta.name);
            }

            LoadedAnnotations::applyMethod(*methodDef, methodMeta, isStatic);  // MYT-108, MYT-110

            if (isStatic)
            {
                classDef->addStaticMethod(methodMeta.name, methodDef);
            }
            else
            {
                classDef->addInstanceMethod(methodMeta.name, methodDef);
            }
        }
    }

    void BytecodeService::addConstructorsToClass(
        const std::vector<vm::bytecode::BytecodeProgram::ConstructorMetadata>& constructors,
        std::shared_ptr<runtimeTypes::klass::ClassDefinition> classDef)
    {
        using namespace runtimeTypes::klass;

        for (const auto& ctorMeta : constructors)
        {
            const auto params = LoadedDefinitionFacts::constructorParameters(ctorMeta);

            // MYT-611: the declared access (every loaded constructor was public).
            auto ctorDef = std::make_shared<ConstructorDefinition>(
                params,
                nullptr,
                LoadedDefinitionFacts::constructorAccess(ctorMeta)
            );
            LoadedDefinitionFacts::applyConstructor(*ctorDef, ctorMeta);  // MYT-545

            LoadedAnnotations::applyConstructor(*ctorDef, ctorMeta);  // MYT-108, MYT-110
            classDef->addConstructor(ctorDef);
        }
    }
}
