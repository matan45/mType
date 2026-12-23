#include "LibrarySymbolProvider.hpp"
#include <cstddef>
#include "../../services/LoadedAnnotations.hpp"
#include "../../services/LoadedDefinitionFacts.hpp"
#include "../../services/LoadedSourceFiles.hpp"
#include "../../services/ParentRelinker.hpp"
#include "../../validation/AnnotationValidator.hpp"
#include "../../environment/registry/ClassDefinition.hpp"
#include "../../environment/registry/InterfaceDefinition.hpp"
#include "../../environment/registry/InterfaceRegistry.hpp"
#include "../../environment/registry/TypeKindClash.hpp"
#include "../../environment/registry/FieldDefinition.hpp"
#include "../../environment/registry/MethodDefinition.hpp"
#include "../../environment/registry/ConstructorDefinition.hpp"
#include "../../environment/registry/FunctionDefinition.hpp"
#include "../../environment/registry/ClassRegistry.hpp"
#include "../../environment/registry/FunctionRegistry.hpp"
#include "../../types/RecordedType.hpp"
#include "../../types/UnifiedType.hpp"
#include "../../value/ParameterType.hpp"
#include "../../ast/GenericTypeParameter.hpp"

namespace project::mtclib
{
    namespace
    {
        value::ParameterType stringToParameterType(const std::string& typeName)
        {
            if (typeName == "int") return value::ParameterType(value::ValueType::INT);
            if (typeName == "float") return value::ParameterType(value::ValueType::FLOAT);
            if (typeName == "bool") return value::ParameterType(value::ValueType::BOOL);
            if (typeName == "string") return value::ParameterType(value::ValueType::STRING);
            if (typeName == "void") return value::ParameterType(value::ValueType::VOID);
            return value::ParameterType::forClass(typeName);
        }

        value::ValueType stringToValueType(const std::string& typeName)
        {
            if (typeName == "int") return value::ValueType::INT;
            if (typeName == "float") return value::ValueType::FLOAT;
            if (typeName == "bool") return value::ValueType::BOOL;
            if (typeName == "string") return value::ValueType::STRING;
            if (typeName == "void") return value::ValueType::VOID;
            return value::ValueType::OBJECT;
        }

        // The name `name` is imported as, "" when it has no alias.
        std::string aliasOf(const std::unordered_map<std::string, std::string>& aliases, const std::string& name)
        {
            const auto it = aliases.find(name);
            return it != aliases.end() ? it->second : std::string();
        }

        // MYT-718: throws when a name the selected definitions take is already
        // a type of the other kind. A name taken by the same kind is not
        // reported here: see registerClassStubs.
        void requireKindsAgree(const vm::bytecode::BytecodeProgram& program, const environment::Environment& environment,
                               const std::unordered_set<std::string>& filter,
                               const std::unordered_map<std::string, std::string>& aliases,
                               const std::string& libraryName)
        {
            using environment::registry::TypeKindClash;
            const auto check = [&](const std::string& name, TypeKindClash::Kind kind)
            {
                if (!filter.empty() && filter.find(name) == filter.end()) return;
                const std::string alias = aliasOf(aliases, name);
                const auto clash = TypeKindClash::find(environment, alias.empty() ? name : alias, kind);
                if (!clash) return;
                throw std::runtime_error("Symbol conflict" +
                    (libraryName.empty() ? "" : " in library '" + libraryName + "'") + ": " + *clash);
            };
            for (const auto& classMeta : program.getClasses()) check(classMeta.name, TypeKindClash::Kind::Class);
            for (const auto& ifaceMeta : program.getInterfaces()) check(ifaceMeta.name, TypeKindClash::Kind::Interface);
        }

        template <typename Definition>
        bool comesFrom(const Definition& definition, const std::string& libraryName)
        {
            return !libraryName.empty() && definition.getOrigin().library == libraryName;
        }
    }

    void LibrarySymbolProvider::registerLibrarySymbols(
        const MtcLibProgram& library,
        std::shared_ptr<environment::Environment> environment)
    {
        // No filter — register everything
        registerLibrarySymbols(library, environment, {});
    }

    void LibrarySymbolProvider::registerLibrarySymbols(
        const MtcLibProgram& library,
        std::shared_ptr<environment::Environment> environment,
        const std::vector<std::string>& selectedSymbols)
    {
        registerLibrarySymbols(library, environment, selectedSymbols, {});
    }

    void LibrarySymbolProvider::registerLibrarySymbols(
        const MtcLibProgram& library,
        std::shared_ptr<environment::Environment> environment,
        const std::vector<std::string>& selectedSymbols,
        const std::unordered_map<std::string, std::string>& aliases)
    {
        // MYT-556: the definitions come from this library.
        registerLibrarySymbols(library.bytecodeProgram, environment, selectedSymbols, aliases, library.metadata.name);
    }

    void LibrarySymbolProvider::registerLibrarySymbols(
        const vm::bytecode::BytecodeProgram& program,
        std::shared_ptr<environment::Environment> environment,
        const std::vector<std::string>& selectedSymbols,
        const std::unordered_map<std::string, std::string>& aliases,
        const std::string& libraryName)
    {
        // Build filter set (empty = allow all)
        std::unordered_set<std::string> filter(selectedSymbols.begin(), selectedSymbols.end());

        // Before anything is registered, so a refused library leaves no trace.
        requireKindsAgree(program, *environment, filter, aliases, libraryName);

        // MYT-548: the annotation declarations first (their defaults and
        // meta-annotations), as BytecodeService does for a .mtc.
        services::LoadedAnnotations::registerDeclarations(*environment, program.getAnnotationDeclarations());

        // Register in order: interfaces first (classes may implement them)
        registerInterfaceStubs(program, environment, filter, aliases, libraryName);
        registerClassStubs(program, environment, filter, aliases, libraryName);
        registerFunctionStubs(program, environment, filter, aliases);
    }

    void LibrarySymbolProvider::registerClassStubs(
        const vm::bytecode::BytecodeProgram& program,
        std::shared_ptr<environment::Environment> environment,
        const std::unordered_set<std::string>& filter,
        const std::unordered_map<std::string, std::string>& aliases,
        const std::string& libraryName)
    {
        using namespace runtimeTypes::klass;

        auto classRegistry = environment->getClassRegistry();
        if (!classRegistry) return;

        // Two-pass approach: first create all stubs, then link parent classes
        std::unordered_map<std::string, std::shared_ptr<ClassDefinition>> classMap;

        // === Pass 1: Create all ClassDefinition stubs ===
        for (const auto& classMeta : program.getClasses()) {
            // Skip if not in filter (when filter is active)
            if (!filter.empty() && filter.find(classMeta.name) == filter.end()) continue;
            // Detect name collision with already-registered class from another library.
            // Design choice: selective imports (user explicitly named the symbol) throw on
            // conflict so the user gets a clear error. Wildcard imports silently skip
            // duplicates ("first-loaded wins") because transitive stdlib classes like
            // Object/Exception commonly appear in multiple libraries — erroring on those
            // would break every multi-library project. A future improvement could emit a
            // diagnostic warning for non-stdlib wildcard collisions.
            // MYT-663: an alias avoids the collision (see the header).
            const std::string alias = aliasOf(aliases, classMeta.name);
            const auto existing = classRegistry->findClass(classMeta.name);
            if (existing && !alias.empty() && comesFrom(*existing, libraryName)) {
                classRegistry->registerClass(alias, existing);
                continue;
            }
            if (existing && alias.empty()) {
                if (!filter.empty()) {
                    throw std::runtime_error(
                        "Symbol conflict: class '" + classMeta.name +
                        "' is already defined. Use selective import to choose which library to use.");
                }
                continue;  // Wildcard import: skip silently (first-loaded wins)
            }

            // Create ClassDefinition stub (MYT-545: type parameters with their bounds)
            auto classDef = std::make_shared<ClassDefinition>(
                classMeta.name,
                services::LoadedDefinitionFacts::typeParameters(classMeta.genericParameters,
                                                                classMeta.genericParameterBounds));
            services::LoadedDefinitionFacts::applyClass(*classDef, classMeta);
            // MYT-556: only the definitions this load creates are the library's
            // (a class another program registered first is skipped above).
            classDef->setOrigin(runtimeTypes::klass::DefinitionOrigin{
                libraryName, services::LoadedSourceFiles::ofClass(program, classMeta)});

            if (!classMeta.parentClassName.empty()) {
                classDef->setParentClassName(classMeta.parentClassName);
            }
            classDef->setImplementedInterfaces(classMeta.implementedInterfaces);
            classDef->setAbstract(classMeta.isAbstract);
            classDef->setFinal(classMeta.isFinal);
            classDef->setValueClass(classMeta.isValueClass);
            services::LoadedAnnotations::applyClass(*classDef, classMeta);  // MYT-548

            // Add field stubs
            auto addFields = [&](const std::vector<vm::bytecode::BytecodeProgram::FieldMetadata>& fields, bool isStatic) {
                for (const auto& fieldMeta : fields) {
                    // MYT-612: the recorded type (every field was an OBJECT
                    // of a class named by the record, "int" included).
                    auto fieldDef = std::make_shared<FieldDefinition>(
                        fieldMeta.name,
                        ::types::RecordedType::valueType(fieldMeta.type),
                        ::types::RecordedType::unifiedType(fieldMeta.type),
                        std::monostate{},
                        isStatic,
                        fieldMeta.isFinal,
                        fieldMeta.isPrivate ? ast::AccessModifier::PRIVATE
                            : (fieldMeta.isProtected ? ast::AccessModifier::PROTECTED : ast::AccessModifier::PUBLIC)
                    );
                    services::LoadedDefinitionFacts::applyField(*fieldDef, fieldMeta);  // MYT-611
                    services::LoadedAnnotations::applyField(*fieldDef, fieldMeta);      // MYT-548
                    if (isStatic) {
                        classDef->addStaticField(fieldMeta.name, fieldDef);
                    } else {
                        classDef->addInstanceField(fieldMeta.name, fieldDef);
                    }
                }
            };

            addFields(classMeta.instanceFields, false);
            addFields(classMeta.staticFields, true);

            // Add method stubs (no bytecode body — stubs only for type checking)
            auto addMethods = [&](const std::vector<vm::bytecode::BytecodeProgram::MethodMetadata>& methods, bool isStatic) {
                for (const auto& methodMeta : methods) {
                    // MYT-612: parameters keep their recorded class, with the
                    // implicit `this` of an instance method.
                    auto params = services::LoadedDefinitionFacts::methodParameters(methodMeta, isStatic);

                    ast::AccessModifier access = methodMeta.isPrivate ? ast::AccessModifier::PRIVATE
                        : (methodMeta.isProtected ? ast::AccessModifier::PROTECTED : ast::AccessModifier::PUBLIC);

                    auto methodDef = std::make_shared<MethodDefinition>(
                        methodMeta.name,
                        ::types::RecordedType::valueType(methodMeta.returnType),
                        params,
                        nullptr,  // no body — stub only
                        isStatic,
                        access
                    );
                    methodDef->setFinal(methodMeta.isFinal);
                    methodDef->setAbstract(methodMeta.isAbstract);
                    services::LoadedDefinitionFacts::applyMethod(*methodDef, methodMeta);  // MYT-611
                    services::LoadedAnnotations::applyMethod(*methodDef, methodMeta, isStatic);  // MYT-548
                    if (methodMeta.isAbstract) {
                        classDef->addAbstractMethod(methodMeta.name);  // MYT-548, as BytecodeService
                    }

                    classDef->addMethod(methodDef);
                }
            };

            addMethods(classMeta.instanceMethods, false);
            addMethods(classMeta.staticMethods, true);

            // Add constructor stubs
            for (const auto& ctorMeta : classMeta.constructors) {
                const auto params = services::LoadedDefinitionFacts::constructorParameters(ctorMeta);
                auto ctorDef = std::make_shared<ConstructorDefinition>(
                    params, nullptr, services::LoadedDefinitionFacts::constructorAccess(ctorMeta));  // MYT-611
                services::LoadedDefinitionFacts::applyConstructor(*ctorDef, ctorMeta);  // MYT-545
                services::LoadedAnnotations::applyConstructor(*ctorDef, ctorMeta);      // MYT-548
                classDef->addConstructor(ctorDef);
            }

            classMap[classMeta.name] = classDef;
            if (!existing && !environment->findInterface(classMeta.name))
            {
                classRegistry->registerClass(classMeta.name, classDef);
            }
            if (!alias.empty()) classRegistry->registerClass(alias, classDef);
        }

        // === Pass 2: Link parent classes (MYT-548: none recorded = Object) ===
        for (const auto& classMeta : program.getClasses()) {
            auto it = classMap.find(classMeta.name);
            if (it == classMap.end()) continue;

            auto& classDef = it->second;

            // Library-internal parent first, then the environment (e.g.
            // Object, Exception from the stdlib). MYT-592: by base name, with
            // the recorded type arguments mapped (generic parents).
            services::LoadedDefinitionFacts::linkParent(*classDef, classMeta.parentClassName,
                [&](const std::string& name) -> std::shared_ptr<runtimeTypes::klass::ClassDefinition> {
                    auto parentIt = classMap.find(name);
                    if (parentIt != classMap.end()) return parentIt->second;
                    return classRegistry->findClass(name);
                });
        }

        // MYT-719: classes registered before this library that extend its
        // classes (the main program's) get their parent now.
        services::ParentRelinker::relink(*classRegistry);

        // MYT-611: with every stub populated and linked.
        services::LoadedDefinitionFacts::restoreTrivialConstructors(program.getClasses(), classMap);

        // MYT-548: the annotations' checks and the defaults of the parameters
        // a use left out, as BytecodeService does for a .mtc (only the given
        // arguments are recorded).
        for (const auto& [name, classDef] : classMap) {
            ::validation::AnnotationValidator::validateClassAnnotations(classDef, environment);
        }
    }

    void LibrarySymbolProvider::registerInterfaceStubs(
        const vm::bytecode::BytecodeProgram& program,
        std::shared_ptr<environment::Environment> environment,
        const std::unordered_set<std::string>& filter,
        const std::unordered_map<std::string, std::string>& aliases,
        const std::string& libraryName)
    {
        auto interfaceRegistry = environment->getInterfaceRegistry();
        if (!interfaceRegistry) return;

        for (const auto& ifaceMeta : program.getInterfaces()) {
            if (!filter.empty() && filter.find(ifaceMeta.name) == filter.end()) continue;
            const std::string alias = aliasOf(aliases, ifaceMeta.name);
            const auto existing = interfaceRegistry->findInterface(ifaceMeta.name);
            if (existing && alias.empty()) continue;
            if (existing && comesFrom(*existing, libraryName)) {
                interfaceRegistry->registerInterface(alias, existing);
                continue;
            }

            auto interfaceDef = std::make_shared<runtimeTypes::klass::InterfaceDefinition>(
                ifaceMeta.name,
                services::LoadedDefinitionFacts::typeParameters(ifaceMeta.genericParameters,
                                                                ifaceMeta.genericParameterBounds),  // MYT-545
                ifaceMeta.extendsInterfaces);
            interfaceDef->setFinal(ifaceMeta.isFinal);
            interfaceDef->setOrigin(runtimeTypes::klass::DefinitionOrigin{
                libraryName, services::LoadedSourceFiles::ofInterface(ifaceMeta)});  // MYT-556

            for (const auto& methodMeta : ifaceMeta.methods) {
                auto signature = services::LoadedDefinitionFacts::interfaceMethod(methodMeta);  // MYT-612
                services::LoadedAnnotations::applyInterfaceMethod(signature, methodMeta);  // MYT-651
                interfaceDef->addMethodSignature(signature);
            }
            services::LoadedAnnotations::applyInterface(*interfaceDef, ifaceMeta);  // MYT-548

            if (!existing && !environment->findClass(ifaceMeta.name))
            {
                interfaceRegistry->registerInterface(ifaceMeta.name, interfaceDef);
            }
            if (!alias.empty()) interfaceRegistry->registerInterface(alias, interfaceDef);
        }
    }

    void LibrarySymbolProvider::registerFunctionStubs(
        const vm::bytecode::BytecodeProgram& program,
        std::shared_ptr<environment::Environment> environment,
        const std::unordered_set<std::string>& filter,
        const std::unordered_map<std::string, std::string>& aliases)
    {
        auto functionRegistry = environment->getFunctionRegistry();
        if (!functionRegistry) return;
        const auto nativeRegistry = environment->getNativeRegistry();

        for (const auto& [name, funcMeta] : program.getFunctions()) {
            // Skip internal/compiler-generated functions
            if (name.find("__") == 0) continue;
            // A program lists the natives it was compiled against, without
            // their parameters: a stub would hide the real `print` from a
            // call outside a class.
            if (funcMeta.isNative) continue;
            // Skip if not in filter (when filter is active)
            if (!filter.empty() && filter.find(name) == filter.end()) continue;
            // A native the consumer has itself. The library's metadata of it has
            // no parameter types, so as a script function it accepted no
            // argument: `print("x")` had no matching overload (MYT-721).
            if (funcMeta.isNative && nativeRegistry && nativeRegistry->hasNativeFunction(name)) continue;
            // Skip if already registered (a name added twice would be an
            // overload, and calls to it ambiguous)
            const std::string alias = aliasOf(aliases, name);
            const bool addName = !functionRegistry->hasFunction(name);
            const bool addAlias = !alias.empty() && !functionRegistry->hasFunction(alias);
            if (!addName && !addAlias) continue;

            // Build parameter list with correct ParameterType for primitives
            std::vector<std::pair<std::string, value::ParameterType>> params;
            for (size_t i = 0; i < funcMeta.parameterTypes.size(); ++i) {
                std::string pName = (i < funcMeta.parameterNames.size())
                    ? funcMeta.parameterNames[i] : "p" + std::to_string(i);
                params.emplace_back(pName, stringToParameterType(funcMeta.parameterTypes[i]));
            }

            // Create FunctionDefinition stub
            auto funcDef = std::make_shared<runtimeTypes::global::FunctionDefinition>(
                name, stringToValueType(funcMeta.returnType), funcMeta.returnType, params);
            funcDef->setIsAsync(funcMeta.isAsync);

            // Set generic type parameters
            if (!funcMeta.genericTypeParameters.empty()) {
                std::vector<ast::GenericTypeParameter> genParams;
                for (const auto& gtp : funcMeta.genericTypeParameters) {
                    genParams.push_back(ast::GenericTypeParameter(gtp));
                }
                funcDef->setGenericTypeParameters(genParams);
            }

            if (addName) functionRegistry->registerFunction(name, funcDef);
            if (addAlias) functionRegistry->registerFunction(alias, funcDef);
        }
    }
}
