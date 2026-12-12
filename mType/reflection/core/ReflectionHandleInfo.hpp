#pragma once

#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include "../../environment/registry/FieldDefinition.hpp"
#include "../../environment/registry/MethodDefinition.hpp"
#include "../../environment/registry/ConstructorDefinition.hpp"
#include "../../ast/nodes/annotations/AnnotationNode.hpp"

namespace reflection
{
    /**
     * @brief Type tag for efficient handle type lookup
     */
    enum class HandleType : uint8_t
    {
        CLASS,
        FIELD,
        METHOD,
        CONSTRUCTOR,
        ANNOTATION
    };

    /**
     * @brief Information associated with a field handle
     */
    struct FieldHandleInfo
    {
        std::shared_ptr<runtimeTypes::klass::FieldDefinition> field;
        int64_t classHandle;
        std::string fieldName;
    };

    /**
     * @brief Information associated with a method handle
     */
    struct MethodHandleInfo
    {
        std::shared_ptr<runtimeTypes::klass::MethodDefinition> method;
        int64_t classHandle;
        std::string methodName;
        size_t userParamCount = 0;
    };

    /**
     * @brief Information associated with a constructor handle
     */
    struct ConstructorHandleInfo
    {
        std::shared_ptr<runtimeTypes::klass::ConstructorDefinition> constructor;
        int64_t classHandle;
        int constructorIndex;
    };

    /**
     * @brief Information associated with an annotation handle
     *
     * MYT-540: ownerClassHandle is the class whose declaration (or member)
     * carries the annotation, so unloading that class drops the handle;
     * 0 for an annotation on an annotation definition.
     */
    struct AnnotationHandleInfo
    {
        std::shared_ptr<ast::nodes::annotations::AnnotationNode> annotation;
        std::string annotationName;
        int64_t ownerClassHandle = 0;
    };

    struct FieldLookupKey
    {
        int64_t classHandle;
        bool declaredOnly;
        std::string fieldName;

        bool operator==(const FieldLookupKey& other) const
        {
            return classHandle == other.classHandle &&
                   declaredOnly == other.declaredOnly &&
                   fieldName == other.fieldName;
        }
    };

    struct MethodLookupKey
    {
        int64_t classHandle;
        size_t paramCount;
        bool declaredOnly;
        std::string methodName;

        bool operator==(const MethodLookupKey& other) const
        {
            return classHandle == other.classHandle &&
                   paramCount == other.paramCount &&
                   declaredOnly == other.declaredOnly &&
                   methodName == other.methodName;
        }
    };

    struct ConstructorLookupKey
    {
        int64_t classHandle;
        size_t paramCount;
        bool declaredOnly;

        bool operator==(const ConstructorLookupKey& other) const
        {
            return classHandle == other.classHandle &&
                   paramCount == other.paramCount &&
                   declaredOnly == other.declaredOnly;
        }
    };

    struct FieldLookupKeyHash
    {
        size_t operator()(const FieldLookupKey& key) const;
    };

    struct MethodLookupKeyHash
    {
        size_t operator()(const MethodLookupKey& key) const;
    };

    struct ConstructorLookupKeyHash
    {
        size_t operator()(const ConstructorLookupKey& key) const;
    };
}
