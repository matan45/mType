#include "LoadedDefinitionFacts.hpp"
#include <cstddef>
#include <cstdint>
#include <optional>
#include <unordered_set>
#include <utility>
#include "../environment/registry/ClassDefinition.hpp"
#include "../environment/registry/ConstructorDefinition.hpp"
#include "../environment/registry/FieldDefinition.hpp"
#include "../environment/registry/InterfaceDefinition.hpp"
#include "../types/TypeSubstitutionService.hpp"
#include "../environment/registry/MethodDefinition.hpp"
#include "../types/RecordedType.hpp"
#include "../types/TypeConversionUtils.hpp"
#include "../vm/compiler/visitors/TrivialConstructorMarker.hpp"

namespace services
{
    namespace
    {
        constexpr const char* kObjectClass = "Object";
    }

    namespace
    {
        using runtimeTypes::klass::ClassDefinition;
        using runtimeTypes::klass::FieldNullability;
        using ClassMetadata = vm::bytecode::BytecodeProgram::ClassMetadata;
        using Copies = std::vector<std::pair<std::string, size_t>>;

        std::string parameterName(const std::vector<std::string>& names, size_t index)
        {
            return index < names.size() ? names[index] : "p" + std::to_string(index);
        }

        // The copies with the class's field indices; nullopt when a field is
        // not in the loaded class.
        std::optional<std::vector<std::pair<size_t, size_t>>> withFieldIndices(const ClassDefinition& classDef,
                                                                               const Copies& copies)
        {
            std::vector<std::pair<size_t, size_t>> indexed;
            indexed.reserve(copies.size());
            for (const auto& [fieldName, parameterIndex] : copies)
            {
                const size_t fieldIndex = classDef.getFieldIndex(fieldName);
                if (fieldIndex == SIZE_MAX)
                {
                    return std::nullopt;
                }
                indexed.emplace_back(fieldIndex, parameterIndex);
            }
            return indexed;
        }

        struct Restorer
        {
            std::unordered_map<std::string, const ClassMetadata*> metadataByName;
            const LoadedDefinitionFacts::ClassMap& classMap;
            std::unordered_set<std::string> done;

            void restore(const std::string& className)
            {
                const auto metadata = metadataByName.find(className);
                const auto definition = classMap.find(className);
                if (metadata == metadataByName.end() || definition == classMap.end() ||
                    !done.insert(className).second)
                {
                    return;
                }
                const ClassMetadata& classMeta = *metadata->second;
                const auto& classDef = definition->second;
                // The parent first: a constructor is trivial only above a
                // parent whose default constructor is trivially empty.
                restore(::types::TypeConversionUtils::extractBaseTypeName(classMeta.parentClassName));

                // MYT-719: with an ancestor still missing the field indices are
                // unknown, and what its constructor does too.
                if (classDef->hasUnresolvedAncestor())
                {
                    return;
                }

                // As at compile time, the rule applies to a declared parent.
                const bool parentAllows =
                    classMeta.parentClassName.empty() ||
                    vm::compiler::visitors::TrivialConstructorMarker::superConstructorIsEmpty(classDef);
                const auto& constructors = classDef->getConstructors();
                if (!parentAllows || constructors.size() != classMeta.constructors.size())
                {
                    return;
                }
                for (size_t i = 0; i < constructors.size(); ++i)
                {
                    const auto& ctorMeta = classMeta.constructors[i];
                    auto indexed = ctorMeta.trivial ? withFieldIndices(*classDef, ctorMeta.trivialAssignments)
                                                    : std::nullopt;
                    if (indexed)
                    {
                        constructors[i]->setTrivialFieldAssignments(ctorMeta.trivialAssignments, std::move(*indexed));
                    }
                }
            }
        };
    }

    void LoadedDefinitionFacts::applyField(runtimeTypes::klass::FieldDefinition& field,
                                           const Program::FieldMetadata& metadata)
    {
        if (metadata.nullability <= static_cast<uint8_t>(FieldNullability::NonNull))
        {
            field.setDeclaredNullability(static_cast<FieldNullability>(metadata.nullability));
        }
        field.setUnifiedType(::types::RecordedType::unifiedType(metadata.type));  // MYT-612
    }

    void LoadedDefinitionFacts::applyMethod(runtimeTypes::klass::MethodDefinition& method,
                                            const Program::MethodMetadata& metadata)
    {
        method.setReturnNullable(metadata.returnNullable);
        method.setParameterNullable(metadata.parameterNullable);  // MYT-596
        method.setMutatesThis(metadata.mutatesThis);  // MYT-631
        // MYT-545 (format v19): the facts the source registrar sets. The type
        // parameters are recorded now, so MYT-630's checks apply as from source.
        method.setIsAsync(metadata.isAsync);
        method.setSynthetic(metadata.isSynthetic);
        method.setGenericTypeParameters(typeParameters(metadata.typeParameters, metadata.typeParameterBounds));
        method.setTypeParameterNamesKnown(true);
        method.setLinkName(metadata.linkName);
        // MYT-612: the declared types, as ClassRegistrar sets them; none when
        // a record is untyped (written before MYT-612).
        method.setReturnType(::types::RecordedType::valueType(metadata.returnType));
        if (auto returnType = ::types::RecordedType::unifiedType(metadata.returnType))
        {
            method.setUnifiedReturnType(std::move(returnType));
        }
        std::vector<std::pair<std::string, ::types::UnifiedTypePtr>> parameters;
        for (size_t i = 0; i < metadata.parameterTypes.size(); ++i)
        {
            auto type = ::types::RecordedType::unifiedType(metadata.parameterTypes[i]);
            if (!type)
            {
                return;
            }
            parameters.emplace_back(parameterName(metadata.parameterNames, i), std::move(type));
        }
        method.setUnifiedParameters(parameters);
    }

    LoadedDefinitionFacts::Parameters LoadedDefinitionFacts::methodParameters(
        const Program::MethodMetadata& metadata, bool isStatic)
    {
        Parameters parameters;
        // An instance method lists `this` first, as one compiled from source
        // does (findInstanceMethod subtracts it from the arity).
        if (!isStatic)
        {
            parameters.emplace_back("this", value::ParameterType(value::ValueType::OBJECT));
        }
        for (size_t i = 0; i < metadata.parameterTypes.size(); ++i)
        {
            auto type = ::types::RecordedType::parameterType(metadata.parameterTypes[i]);
            // MYT-596 (format v17): a parameter declared `?` carries it in its
            // class, interface or array name, as ClassRegistrar::
            // resolveMethodParameterType spells it from source ("Box?"); the
            // recorded type drops it.
            if (i < metadata.parameterNullable.size() && metadata.parameterNullable[i])
            {
                if (type.className) type.className = *type.className + "?";
                if (type.interfaceName) type.interfaceName = *type.interfaceName + "?";
                if (type.arrayElementTypeName) type.arrayElementTypeName = *type.arrayElementTypeName + "?";
            }
            parameters.emplace_back(parameterName(metadata.parameterNames, i), std::move(type));
        }
        return parameters;
    }

    LoadedDefinitionFacts::Parameters LoadedDefinitionFacts::constructorParameters(
        const Program::ConstructorMetadata& metadata)
    {
        Parameters parameters;
        for (size_t i = 0; i < metadata.parameterTypes.size(); ++i)
        {
            // ParameterType::toString: one `?` stands for the nullable flag; a
            // parameterized type has its own before it ("Box<Int>??").
            std::string name = metadata.parameterTypes[i];
            const bool nullable = !name.empty() && name.back() == '?';
            if (nullable)
            {
                name.pop_back();
            }
            auto type = ::types::RecordedType::parameterType(name);
            if (type.className) type.className = name;
            if (type.arrayElementTypeName) type.arrayElementTypeName = name;
            type.nullable = nullable;
            parameters.emplace_back(parameterName(metadata.parameterNames, i), std::move(type));
        }
        return parameters;
    }

    runtimeTypes::klass::MethodSignature LoadedDefinitionFacts::interfaceMethod(
        const Program::InterfaceMethodSignature& metadata)
    {
        auto typeOf = [](const std::string& recorded) {
            auto type = ::types::RecordedType::unifiedType(recorded);
            return type ? type : ::types::UnifiedType::classType(recorded);
        };
        runtimeTypes::klass::MethodSignature signature;
        signature.name = metadata.name;
        signature.returnType = typeOf(metadata.returnType);
        signature.returnNullable = metadata.returnNullable;  // MYT-611
        signature.parameterNullable = metadata.parameterNullable;  // MYT-615
        for (size_t i = 0; i < metadata.parameterTypes.size(); ++i)
        {
            signature.parameters.emplace_back(parameterName(metadata.parameterNames, i),
                                              typeOf(metadata.parameterTypes[i]));
        }
        signature.genericParameters =
            typeParameters(metadata.genericTypeParameters, metadata.genericTypeParameterBounds);  // MYT-545
        signature.isAsync = metadata.isAsync;  // MYT-651 (format v20)
        return signature;
    }

    std::vector<ast::GenericTypeParameter> LoadedDefinitionFacts::typeParameters(
        const std::vector<std::string>& names, const std::vector<std::vector<std::string>>& bounds)
    {
        std::vector<ast::GenericTypeParameter> parameters;
        parameters.reserve(names.size());
        for (size_t i = 0; i < names.size(); ++i)
        {
            parameters.push_back(i < bounds.size() ? ast::GenericTypeParameter(names[i], bounds[i])
                                                   : ast::GenericTypeParameter(names[i]));
        }
        return parameters;
    }

    void LoadedDefinitionFacts::applyConstructor(runtimeTypes::klass::ConstructorDefinition& constructor,
                                                 const Program::ConstructorMetadata& metadata)
    {
        constructor.setLinkName(metadata.linkName);  // MYT-545
    }

    void LoadedDefinitionFacts::applyClass(runtimeTypes::klass::ClassDefinition& classDef,
                                           const Program::ClassMetadata& metadata)
    {
        // MYT-545: anything but PRIVATE (1) reads as the default, PUBLIC.
        classDef.setVisibility(metadata.visibility == static_cast<uint8_t>(ast::VisibilityModifier::PRIVATE)
                                   ? ast::VisibilityModifier::PRIVATE
                                   : ast::VisibilityModifier::PUBLIC);
    }

    ast::AccessModifier LoadedDefinitionFacts::constructorAccess(const Program::ConstructorMetadata& metadata)
    {
        switch (metadata.access)
        {
        case static_cast<uint8_t>(ast::AccessModifier::PRIVATE): return ast::AccessModifier::PRIVATE;
        case static_cast<uint8_t>(ast::AccessModifier::PROTECTED): return ast::AccessModifier::PROTECTED;
        default: return ast::AccessModifier::PUBLIC;
        }
    }

    void LoadedDefinitionFacts::restoreTrivialConstructors(const std::vector<Program::ClassMetadata>& classes,
                                                           const ClassMap& classMap)
    {
        Restorer restorer{{}, classMap, {}};
        for (const auto& classMeta : classes)
        {
            restorer.metadataByName[classMeta.name] = &classMeta;
        }
        for (const auto& classMeta : classes)
        {
            restorer.restore(classMeta.name);
        }
    }

    void LoadedDefinitionFacts::linkParent(runtimeTypes::klass::ClassDefinition& child,
                                           const std::string& recordedParent, const ClassLookup& findClass)
    {
        // MYT-548: no recorded parent is the implicit Object, as from source
        // (ClassRegistrar::linkSingleClass). A loaded class had none:
        // getSuperclass() was null and Object's methods were not inherited.
        if (recordedParent.empty())
        {
            if (child.getName() == kObjectClass) return;
            if (auto object = findClass(kObjectClass)) child.setParentClass(object);
            return;
        }
        const auto [baseName, typeArguments] = ::types::TypeSubstitutionService().parseGenericTypeName(recordedParent);
        auto parent = findClass(baseName);
        if (!parent)
        {
            return;
        }
        child.setParentClass(parent);
        if (typeArguments.empty())
        {
            return;
        }
        std::unordered_map<std::string, std::string> substitutions;
        const auto& parameters = parent->getGenericParameters();
        for (size_t i = 0; i < typeArguments.size() && i < parameters.size(); ++i)
        {
            substitutions[parameters[i].name] = typeArguments[i];
        }
        child.setParentTypeSubstitutionMap(substitutions);
    }
}
