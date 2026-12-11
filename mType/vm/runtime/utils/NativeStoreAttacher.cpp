#include "NativeStoreAttacher.hpp"
#include "../../../value/ObjectInstance.hpp"
#include "../../../value/SpecializedCollections.hpp"
#include "../../../environment/registry/ClassDefinition.hpp"
#include "../../../environment/registry/ClassRegistry.hpp"
#include "../../../constants/StdlibContract.hpp"

namespace vm::runtime::utils
{
    namespace
    {
        namespace stdlib = ::constants::stdlib;
        using Storage = value::SpecializedCollectionStorage;

        value::PrimitiveTypeTag specializableTypeNameToTag(const std::string& typeName)
        {
            if (typeName == "Int" || typeName == "int") return value::PrimitiveTypeTag::INT;
            if (typeName == "Float" || typeName == "float") return value::PrimitiveTypeTag::FLOAT;
            if (typeName == "Bool" || typeName == "bool") return value::PrimitiveTypeTag::BOOL;
            if (typeName == "String" || typeName == "string") return value::PrimitiveTypeTag::STRING;
            return value::PrimitiveTypeTag::NONE;
        }

        bool isStdHashMapClass(const runtimeTypes::klass::ClassDefinition* classDef)
        {
            if (!classDef) return false;
            return classDef->hasField(stdlib::hashMap::KEYS) &&
                   classDef->hasField(stdlib::hashMap::VALUES) &&
                   classDef->hasField(stdlib::hashMap::HASHES) &&
                   classDef->hasField(stdlib::hashMap::CAPACITY) &&
                   classDef->hasField(stdlib::hashMap::COUNT) &&
                   classDef->hasMethod(stdlib::hashMap::CONTAINS_KEY) &&
                   classDef->hasMethod(stdlib::hashMap::GET_KEYS) &&
                   classDef->hasMethod(stdlib::hashMap::GET_VALUES);
        }

        bool isStdHashSetClass(const runtimeTypes::klass::ClassDefinition* classDef)
        {
            if (!classDef) return false;
            return classDef->hasField(stdlib::hashSet::ELEMENTS) &&
                   classDef->hasField(stdlib::hashSet::HASHES) &&
                   classDef->hasField(stdlib::hashSet::CAPACITY) &&
                   classDef->hasField(stdlib::hashSet::COUNT) &&
                   classDef->hasMethod(stdlib::hashSet::CONTAINS) &&
                   classDef->hasMethod(stdlib::hashSet::TO_ARRAY);
        }

        std::shared_ptr<runtimeTypes::klass::ClassDefinition> resolveKeyClass(
            const std::shared_ptr<environment::registry::ClassRegistry>& classRegistry,
            const std::string& keyTypeName)
        {
            if (!classRegistry) return nullptr;
            // Strip generic suffix if present (e.g. "Foo<Int>" → "Foo"). Phase 1
            // requires the K class itself to be non-generic per
            // SpecializedCollectionStorage::isSpecializableShape; a parameterized
            // K is rejected by that gate anyway, so a base-name lookup is fine.
            std::string base = keyTypeName;
            size_t lt = base.find('<');
            if (lt != std::string::npos) base = base.substr(0, lt);
            return classRegistry->findClass(base);
        }

        bool tryAttachShapeCollection(
            runtimeTypes::klass::ObjectInstance* instance,
            Storage::Kind kind,
            const std::shared_ptr<environment::registry::ClassRegistry>& classRegistry,
            const std::string& keyTypeName,
            size_t initialCapacity)
        {
            auto keyClassDef = resolveKeyClass(classRegistry, keyTypeName);
            if (!Storage::isSpecializableShape(keyClassDef.get())) return false;
            auto shape = Storage::buildShapeDescriptor(keyClassDef);
            if (shape.empty()) return false;
            instance->attachSpecializedShapeCollection(kind, std::move(shape), initialCapacity);
            return true;
        }

        // A primitive key gets a primitive store, an eligible class a shape
        // store; any other key type keeps the script path.
        void attachForKeyType(
            runtimeTypes::klass::ObjectInstance* instance,
            Storage::Kind kind,
            const std::string& keyTypeName,
            size_t initialCapacity,
            const std::shared_ptr<environment::registry::ClassRegistry>& classRegistry)
        {
            auto tag = specializableTypeNameToTag(keyTypeName);
            if (Storage::isSpecializableKeyTag(tag))
            {
                instance->attachSpecializedCollection(kind, tag, initialCapacity);
                return;
            }
            tryAttachShapeCollection(instance, kind, classRegistry, keyTypeName, initialCapacity);
        }
    }

    // The capacity the collection's own constructor computes: 32 without an
    // argument; with one, the next power of two from 4 up (the store rounds
    // up). MYT-621: an argument of 0 or less gave 32 here and 4 in
    // HashMap.mt / HashSet.mt, so the two iterated in different orders.
    size_t NativeStoreAttacher::initialCapacity(std::span<const value::Value> ctorArgs)
    {
        if (ctorArgs.size() == 1 && value::isInt(ctorArgs[0]))
        {
            const int64_t requested = value::asInt(ctorArgs[0]);
            return requested > 0 ? static_cast<size_t>(requested) : 4;
        }
        return 32;
    }

    void NativeStoreAttacher::attachIfEligible(
        runtimeTypes::klass::ObjectInstance* instance,
        const std::string& baseClassName,
        const std::unordered_map<std::string, std::string>& genericTypeBindings,
        std::span<const value::Value> ctorArgs,
        const std::shared_ptr<environment::registry::ClassRegistry>& classRegistry)
    {
        if (!instance) return;

        Storage::Kind kind;
        const char* keyTypeParam = nullptr;
        if (baseClassName == stdlib::hashMap::NAME)
        {
            if (!isStdHashMapClass(instance->getClassDefinitionRaw())) return;
            kind = Storage::Kind::MAP;
            keyTypeParam = stdlib::hashMap::KEY_TYPE_PARAM;
        }
        else if (baseClassName == stdlib::hashSet::NAME)
        {
            if (!isStdHashSetClass(instance->getClassDefinitionRaw())) return;
            kind = Storage::Kind::SET;
            keyTypeParam = stdlib::ELEMENT_TYPE_PARAM;
        }
        else
        {
            return;
        }

        auto it = genericTypeBindings.find(keyTypeParam);
        if (it == genericTypeBindings.end()) return;
        attachForKeyType(instance, kind, it->second, initialCapacity(ctorArgs), classRegistry);
    }
}
