#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include "ReflectionHandleInfo.hpp"
#include "../../value/ValueType.hpp"

namespace environment
{
    class Environment;
}

namespace runtimeTypes::klass
{
    class ClassDefinition;
    class ObjectInstance;
}

namespace reflection
{
    /**
     * @brief MYT-543: the field slots of one reflect-library mirror class
     *
     * `classDef` is the library's Class, Field, Method, Constructor or
     * Annotation definition; the slots index its instances' field vectors
     * (SIZE_MAX: the class has no such field).
     */
    struct MirrorLayout
    {
        std::shared_ptr<runtimeTypes::klass::ClassDefinition> classDef;
        size_t nativeHandle = SIZE_MAX;  // _nativeHandle
        size_t name = SIZE_MAX;          // _className (Class) or _name (Field, Method)
        size_t classHandle = SIZE_MAX;   // _classHandle (Field, Method, Constructor)
        size_t accessible = SIZE_MAX;    // _accessible (AccessibleObject)
    };

    /**
     * @brief MYT-543: builds the canonical script object of a reflection id
     *
     * Resolves the reflect library's classes (names in
     * constants/StdlibContract.hpp) through the environment, checks their
     * layout once, caches it, and builds instances natively: no constructor
     * runs (the member constructors are private), every field gets its
     * default and the mirror fields are written by slot. The class registry
     * holds one class per name, so the library's `Class` is the only `Class`
     * a script that imports lib/reflect can have; a script without lib/reflect
     * gets "reflection library class ... is not loaded".
     *
     * Not thread-safe (VM thread), one per ReflectionContext.
     */
    class MirrorFactory
    {
    public:
        /// The layout of `kind`'s mirror class, resolved on first use.
        const MirrorLayout& layout(const std::shared_ptr<environment::Environment>& env, HandleType kind);

        /// The cached layout of `kind`, or nullptr when not resolved yet.
        const MirrorLayout* cachedLayout(HandleType kind) const;

        /**
         * @brief A new mirror object for `handle`
         * @param name        the canonical class name, or the member name
         * @param classHandle the declaring class of a member (unused otherwise)
         */
        value::Value create(const std::shared_ptr<environment::Environment>& env, HandleType kind,
                            int64_t handle, const std::string& name, int64_t classHandle);

        /// Whether `classDef` is the definition behind a cached layout.
        bool isMirrorClass(const runtimeTypes::klass::ClassDefinition* classDef) const;

        /// Forgets every cached layout (rebuild, unload of a reflect class).
        void invalidate();

        /// The reflect-library class name of `kind` ("Field").
        static const char* className(HandleType kind);

    private:
        std::array<MirrorLayout, 5> layouts;

        static MirrorLayout resolve(const std::shared_ptr<environment::Environment>& env, HandleType kind);
    };
}
