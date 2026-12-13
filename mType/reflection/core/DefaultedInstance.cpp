#include "DefaultedInstance.hpp"
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>
#include "../../environment/registry/ClassDefinition.hpp"
#include "../../environment/registry/FieldDefinition.hpp"
#include "../../value/ObjectInstance.hpp"
#include "../../value/ObjectInstancePool.hpp"

namespace reflection
{
    namespace
    {
        // Matches ObjectInstanceHelper::initializeObjectFields: the declared
        // initial value, else the type's default.
        value::Value initialValueOf(const runtimeTypes::klass::FieldDefinition& field)
        {
            const value::Value& declared = field.getValue();
            if (!value::isVoid(declared)) return declared;
            switch (field.getType())
            {
                case value::ValueType::INT: return static_cast<int64_t>(0);
                case value::ValueType::FLOAT: return 0.0;
                case value::ValueType::BOOL: return false;
                case value::ValueType::STRING: return std::string();
                default: return nullptr;
            }
        }
    }

    std::shared_ptr<runtimeTypes::klass::ObjectInstance> DefaultedInstance::create(
        const std::shared_ptr<runtimeTypes::klass::ClassDefinition>& classDef)
    {
        constexpr int MAX_DEPTH = 100;
        std::vector<std::shared_ptr<runtimeTypes::klass::ClassDefinition>> hierarchy;
        for (auto level = classDef; level && hierarchy.size() < MAX_DEPTH; level = level->getParentClass())
        {
            hierarchy.push_back(level);
        }

        auto instance = value::ObjectInstancePool::getInstance().acquire(classDef);
        instance->ensureFieldVector();
        for (auto it = hierarchy.rbegin(); it != hierarchy.rend(); ++it)
        {
            const auto& level = *it;
            for (const auto& [name, field] : level->getInstanceFields())
            {
                value::Value initial = initialValueOf(*field);
                // MYT-212: the declaring class's own slot, so a shadowing
                // child field is not overwritten.
                size_t slot = level->getOwnFieldIndex(name);
                if (slot != SIZE_MAX) instance->setFieldByIndex(slot, initial);
                else instance->setField(name, initial);
            }
        }
        return instance;
    }
}
