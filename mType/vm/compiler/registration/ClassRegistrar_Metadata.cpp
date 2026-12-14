#include "ClassRegistrar.hpp"
#include "AnnotationRetention.hpp"
#include "FunctionRegistrar.hpp"
#include "MemberLinkName.hpp"
#include "../../MethodSignature.hpp"
#include "../../../ast/nodes/classes/MethodNode.hpp"
#include "../../../ast/nodes/classes/ConstructorNode.hpp"
#include "../../../ast/nodes/classes/FieldNode.hpp"
#include "../../../types/TypeConversionUtils.hpp"
#include "../../../types/TypeSubstitutionService.hpp"
#include "../../../types/TypeConversionBridge.hpp"
#include "../../../types/RecordedType.hpp"
#include "../../../environment/registry/ClassDefinition.hpp"
#include "../../../environment/registry/MethodDefinition.hpp"

namespace vm::compiler::registration
{
    namespace
    {
        using Metadata = bytecode::BytecodeProgram;
        using AnnotationNodes = std::vector<std::shared_ptr<ast::nodes::annotations::AnnotationNode>>;

        // MYT-108 / MYT-109: typed-arg annotations, SOURCE-retention stripped
        // so they don't reach the bytecode/runtime layers.
        std::vector<Metadata::AnnotationData> retainedAnnotations(
            const AnnotationNodes& nodes, const std::shared_ptr<environment::Environment>& environment)
        {
            std::vector<Metadata::AnnotationData> retained;
            for (const auto& annotationNode : nodes) {
                if (!annotationNode || !shouldRetainAnnotation(*annotationNode, environment)) continue;
                Metadata::AnnotationData annot;
                populateAnnotationData(annot, *annotationNode);
                retained.push_back(std::move(annot));
            }
            return retained;
        }

        // MYT-110: per-parameter annotations, parallel to the parameters.
        std::vector<std::vector<Metadata::AnnotationData>> parameterAnnotations(
            const std::vector<AnnotationNodes>& perParameter, size_t parameterCount,
            const std::shared_ptr<environment::Environment>& environment)
        {
            std::vector<std::vector<Metadata::AnnotationData>> result(parameterCount);
            for (size_t pi = 0; pi < parameterCount && pi < perParameter.size(); ++pi) {
                result[pi] = retainedAnnotations(perParameter[pi], environment);
            }
            return result;
        }

        // The value type recorded for a parameter without a named type.
        value::ValueType parameterValueType(const std::shared_ptr<ast::GenericType>& genType)
        {
            if (!genType) return value::ValueType::VOID;
            auto uType = ::types::TypeConversionBridge::toUnifiedType(genType);
            return uType->isGenericParameter() ? value::ValueType::OBJECT : uType->toValueType();
        }

        Metadata::FieldMetadata fieldMetadata(const ast::FieldNode& field,
                                              const std::shared_ptr<environment::Environment>& environment)
        {
            Metadata::FieldMetadata fieldMeta;
            fieldMeta.name = field.getName();
            // MYT-612: the declared type ("Box"), not its value type ("object").
            fieldMeta.type = ::types::RecordedType::of(field.getGenericType().get(), field.getType());
            fieldMeta.isStatic = field.getIsStatic();
            fieldMeta.isFinal = field.getIsFinal();
            fieldMeta.isPrivate = field.getAccessModifier() == ast::AccessModifier::PRIVATE;
            fieldMeta.isProtected = field.getAccessModifier() == ast::AccessModifier::PROTECTED;
            // MYT-611 (.mtc v16): the declared `?`, as registerSingleClass records it.
            if (const auto& genericType = field.getGenericType()) {
                fieldMeta.nullability = static_cast<uint8_t>(genericType->isNullable()
                    ? runtimeTypes::klass::FieldNullability::Nullable
                    : runtimeTypes::klass::FieldNullability::NonNull);
            }
            fieldMeta.annotations = retainedAnnotations(field.getAnnotations(), environment);
            return fieldMeta;
        }

        // MYT-545 (.mtc v19): the names of type parameters and, parallel, their bounds.
        void typeParameterFacts(const std::vector<ast::GenericTypeParameter>& params,
                                std::vector<std::string>& names, std::vector<std::vector<std::string>>& bounds)
        {
            for (const auto& param : params) {
                names.push_back(param.name);
                bounds.push_back(param.constraints);
            }
        }

        Metadata::MethodMetadata methodMetadata(const ast::MethodNode& method, const std::string& className,
                                                const std::shared_ptr<environment::Environment>& environment)
        {
            Metadata::MethodMetadata methodMeta;
            methodMeta.name = method.getName();
            // MYT-545 (.mtc v19): the facts reflection reads, as the source registrar sets them.
            methodMeta.isAsync = method.getIsAsync();
            methodMeta.isSynthetic = method.isSynthetic();
            typeParameterFacts(method.getGenericTypeParameters(), methodMeta.typeParameters,
                               methodMeta.typeParameterBounds);
            methodMeta.linkName = MemberLinkName::method(method, className);
            // MYT-612: declared types, as for fields.
            methodMeta.returnType = ::types::RecordedType::of(method.getGenericReturnType().get(), method.getReturnType());
            methodMeta.isStatic = method.getIsStatic();
            methodMeta.isFinal = method.isFinal();
            methodMeta.isPrivate = method.getAccessModifier() == ast::AccessModifier::PRIVATE;
            methodMeta.isProtected = method.getAccessModifier() == ast::AccessModifier::PROTECTED;
            methodMeta.isAbstract = method.isAbstract();
            methodMeta.startOffset = 0;
            // MYT-611 (.mtc v16): the declared `?` of the return type.
            methodMeta.returnNullable = method.getGenericReturnType() && method.getGenericReturnType()->isNullable();

            const auto& genericParams = method.getGenericParameters();
            for (const auto& [paramName, genType] : genericParams) {
                methodMeta.parameterTypes.push_back(::types::RecordedType::of(genType.get(), parameterValueType(genType)));
                methodMeta.parameterNames.push_back(paramName);
                // MYT-596 (.mtc v17): the declared `?` (the recorded type drops it).
                methodMeta.parameterNullable.push_back(genType && genType->isNullable());
            }
            methodMeta.annotations = retainedAnnotations(method.getAnnotations(), environment);
            methodMeta.parameterAnnotations =
                parameterAnnotations(method.getParameterAnnotations(), genericParams.size(), environment);
            return methodMeta;
        }

        // MYT-279 / MYT-602: a static method as a callable function, so
        // caller-side inference (findOverloadMetadata) resolves same-file
        // `Class::staticMethod()` forward references, generic ones included
        // (type parameters and FunctionRegistrar's usage). The shape mirrors
        // collectMethodParameters so MethodCompilerHelper's later overwrite
        // (same qualified name) is byte-compatible.
        Metadata::FunctionMetadata staticMethodFunction(const ast::MethodNode& method)
        {
            Metadata::FunctionMetadata fm;
            const auto& methodGenericParams = method.getGenericParameters();
            for (const auto& [pname, ptype] : methodGenericParams) {
                fm.parameterNames.push_back(pname);
                fm.parameterTypes.push_back(::types::TypeConversionUtils::stripNullable(ptype ? ptype->toString() : "void"));
                fm.parameterNullable.push_back(ptype && ptype->isNullable());
            }
            const auto& genReturn = method.getGenericReturnType();
            fm.returnType = genReturn ? genReturn->toString()
                                      : ::types::TypeConversionUtils::getTypeDisplayName(method.getReturnType());
            fm.startOffset = 0;
            fm.instructionCount = 0;
            fm.localCount = 0;
            fm.parameterCount = fm.parameterNames.size();
            fm.isStatic = true;
            fm.isNative = false;
            fm.isAsync = method.getIsAsync();
            if (method.isGeneric()) {
                for (const auto& param : method.getGenericTypeParameters()) {
                    fm.genericTypeParameters.push_back(param.name);
                }
                fm.parameterTypeParameterUsage = computeParameterTypeParameterUsage(
                    methodGenericParams, method.getGenericTypeParameters());
            }
            return fm;
        }

        Metadata::ConstructorMetadata constructorMetadata(const ast::ConstructorNode& ctor, const std::string& className,
                                                          const std::shared_ptr<environment::Environment>& environment)
        {
            Metadata::ConstructorMetadata ctorMeta;
            ctorMeta.startOffset = 0;
            ctorMeta.access = static_cast<uint8_t>(ctor.getAccessModifier());  // MYT-611 (.mtc v16)
            const auto& params = ctor.getParametersWithTypes();
            ctorMeta.linkName = MemberLinkName::constructor(params, className);  // MYT-545 (.mtc v19)
            for (const auto& param : params) {
                ctorMeta.parameterNames.push_back(param.first);
                ctorMeta.parameterTypes.push_back(param.second.toString());
            }
            ctorMeta.annotations = retainedAnnotations(ctor.getAnnotations(), environment);
            ctorMeta.parameterAnnotations =
                parameterAnnotations(ctor.getParameterAnnotations(), params.size(), environment);
            return ctorMeta;
        }

        // The class's own facts (no members).
        Metadata::ClassMetadata classHeaderMetadata(const ast::ClassNode& classNode,
                                                    const std::shared_ptr<environment::Environment>& environment)
        {
            Metadata::ClassMetadata metadata;
            metadata.name = classNode.getClassName();
            metadata.parentClassName = classNode.hasParentClass() ? classNode.getParentClassName() : "";
            metadata.isAbstract = classNode.isAbstract();
            metadata.isFinal = classNode.isFinal();
            metadata.isValueClass = classNode.isValueClass();
            metadata.implementedInterfaces = classNode.getImplementedInterfaces();
            // MYT-545 (.mtc v19): bounds beside the names, and the visibility.
            typeParameterFacts(classNode.getGenericParameters(), metadata.genericParameters,
                               metadata.genericParameterBounds);
            metadata.visibility = static_cast<uint8_t>(classNode.getVisibility());
            metadata.annotations = retainedAnnotations(classNode.getAnnotations(), environment);
            return metadata;
        }
    }

    bytecode::BytecodeProgram::ClassMetadata ClassRegistrar::extractClassMetadata(ast::ClassNode* classNode) const
    {
        bytecode::BytecodeProgram::ClassMetadata metadata = classHeaderMetadata(*classNode, environment);
        const std::string& className = classNode->getClassName();

        for (const auto& fieldNode : classNode->getFields()) {
            auto* field = dynamic_cast<ast::FieldNode*>(fieldNode.get());
            if (!field) continue;
            auto& target = field->getIsStatic() ? metadata.staticFields : metadata.instanceFields;
            target.push_back(fieldMetadata(*field, environment));
        }

        for (const auto& methodNode : classNode->getMethods()) {
            auto* method = dynamic_cast<ast::MethodNode*>(methodNode.get());
            if (!method) continue;
            auto& target = method->getIsStatic() ? metadata.staticMethods : metadata.instanceMethods;
            target.push_back(methodMetadata(*method, className, environment));
            target.back().mutatesThis = methodsChangingThis.count(method) > 0;  // MYT-631 (.mtc v18)
            if (method->getIsStatic()) {
                registerStaticMethodFunction(*method, className);
            }
        }

        for (const auto& ctorNode : classNode->getConstructors()) {
            if (auto* ctor = dynamic_cast<ast::ConstructorNode*>(ctorNode.get())) {
                metadata.constructors.push_back(constructorMetadata(*ctor, className, environment));
            }
        }

        // MYT-611 (.mtc v16): a class that declares no constructor still has
        // one (registerSingleClass adds it; its bytecode runs the field
        // initializers). Without a record, a loaded class had no constructor
        // and `new P()` skipped the initializers.
        if (classNode->getConstructors().empty()) {
            bytecode::BytecodeProgram::ConstructorMetadata implicitCtor;
            implicitCtor.startOffset = 0;
            implicitCtor.access = static_cast<uint8_t>(ast::AccessModifier::PUBLIC);
            implicitCtor.linkName = MemberLinkName::constructor({}, className);  // MYT-545 (.mtc v19)
            metadata.constructors.push_back(implicitCtor);
        }
        return metadata;
    }

    void ClassRegistrar::registerStaticMethodFunction(const ast::MethodNode& method, const std::string& ownerClassName) const
    {
        auto fm = staticMethodFunction(method);
        const std::string qualifiedName = vm::MethodSignature(method.getName(), fm.parameterTypes)
            .toMangledName(ownerClassName, /*isStatic=*/true);
        fm.name = qualifiedName;
        program.registerFunction(qualifiedName, fm);
        // Bare "Class::method" entry: callers parse `A::names()` into a
        // FunctionCallNode named "A::names" (no $static, no /sig), and
        // findOverloadMetadata's exact-match lookup uses that raw name.
        // Mirrors FunctionRegistrar registering both the bare funcName and
        // mangledName for free functions.
        program.registerFunction(ownerClassName + "::" + method.getName(), fm);
    }

    std::vector<std::string> ClassRegistrar::parseGenericTypeArguments(const std::string& classNameWithGenerics) const
    {
        std::vector<std::string> typeArgs;

        size_t start = classNameWithGenerics.find('<');
        if (start == std::string::npos) {
            return typeArgs;
        }

        size_t end = classNameWithGenerics.rfind('>');
        if (end == std::string::npos || end <= start) {
            return typeArgs;
        }

        std::string argsStr = classNameWithGenerics.substr(start + 1, end - start - 1);

        // Top-level comma split, respecting nested angle brackets.
        std::string current;
        int depth = 0;

        for (char c : argsStr) {
            if (c == '<') {
                depth++;
                current += c;
            } else if (c == '>') {
                depth--;
                current += c;
            } else if (c == ',' && depth == 0) {
                size_t firstNonSpace = current.find_first_not_of(" \t");
                size_t lastNonSpace = current.find_last_not_of(" \t");
                if (firstNonSpace != std::string::npos) {
                    typeArgs.push_back(current.substr(firstNonSpace, lastNonSpace - firstNonSpace + 1));
                }
                current.clear();
            } else if (c != ' ' && c != '\t') {
                if (!current.empty() || (c != ' ' && c != '\t')) {
                    current += c;
                }
            } else if (!current.empty()) {
                current += c;
            }
        }

        size_t firstNonSpace = current.find_first_not_of(" \t");
        size_t lastNonSpace = current.find_last_not_of(" \t");
        if (firstNonSpace != std::string::npos) {
            typeArgs.push_back(current.substr(firstNonSpace, lastNonSpace - firstNonSpace + 1));
        }

        return typeArgs;
    }

    void ClassRegistrar::parseAndStoreTypeSubstitutions(
        std::shared_ptr<runtimeTypes::klass::ClassDefinition> childClass,
        const std::string& parentClassNameWithGenerics,
        std::shared_ptr<runtimeTypes::klass::ClassDefinition> parentClass
    ) const
    {
        // "Processor<String>" → ["String"]
        auto typeArgs = parseGenericTypeArguments(parentClassNameWithGenerics);

        // Processor<T> → ["T"]
        const auto& parentGenericParams = parentClass->getGenericParameters();

        std::unordered_map<std::string, std::string> substitutionMap;
        size_t numParams = std::min(typeArgs.size(), parentGenericParams.size());
        for (size_t i = 0; i < numParams; ++i) {
            substitutionMap[parentGenericParams[i].name] = typeArgs[i];
        }

        childClass->setParentTypeSubstitutionMap(substitutionMap);
    }

    void ClassRegistrar::parseAndStoreUnifiedTypeSubstitutions(
        std::shared_ptr<runtimeTypes::klass::ClassDefinition> childClass,
        const std::string& parentClassNameWithGenerics,
        std::shared_ptr<runtimeTypes::klass::ClassDefinition> parentClass
    ) const
    {
        auto typeArgsStrings = parseGenericTypeArguments(parentClassNameWithGenerics);

        std::vector<::types::UnifiedTypePtr> typeArgs;
        for (const auto& argStr : typeArgsStrings) {
            typeArgs.push_back(::types::UnifiedType::classType(argStr));
        }

        const auto& parentGenericParams = parentClass->getGenericParameters();

        if (typeSubstitutionService) {
            try {
                auto unifiedSubstitutionMap = typeSubstitutionService->buildSubstitutionMap(
                    parentGenericParams,
                    typeArgs
                );

                std::unordered_map<std::string, std::string> stringSubstitutionMap;
                for (const auto& [paramName, typePtr] : unifiedSubstitutionMap) {
                    if (typePtr) {
                        stringSubstitutionMap[paramName] = typePtr->toString();
                    }
                }

                childClass->setParentTypeSubstitutionMap(stringSubstitutionMap);
            } catch (const std::exception&) {
                parseAndStoreTypeSubstitutions(childClass, parentClassNameWithGenerics, parentClass);
            }
        } else {
            parseAndStoreTypeSubstitutions(childClass, parentClassNameWithGenerics, parentClass);
        }
    }
}
