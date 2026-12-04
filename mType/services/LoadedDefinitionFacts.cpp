#include "LoadedDefinitionFacts.hpp"
#include <cstddef>
#include <cstdint>
#include <optional>
#include <unordered_set>
#include <utility>
#include "../environment/registry/ClassDefinition.hpp"
#include "../environment/registry/ConstructorDefinition.hpp"
#include "../environment/registry/FieldDefinition.hpp"
#include "../environment/registry/MethodDefinition.hpp"
#include "../types/TypeConversionUtils.hpp"
#include "../vm/compiler/visitors/TrivialConstructorMarker.hpp"

namespace services
{
    namespace
    {
        using runtimeTypes::klass::ClassDefinition;
        using runtimeTypes::klass::FieldNullability;
        using ClassMetadata = vm::bytecode::BytecodeProgram::ClassMetadata;
        using Copies = std::vector<std::pair<std::string, size_t>>;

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
    }

    void LoadedDefinitionFacts::applyMethod(runtimeTypes::klass::MethodDefinition& method,
                                            const Program::MethodMetadata& metadata)
    {
        method.setReturnNullable(metadata.returnNullable);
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
}
