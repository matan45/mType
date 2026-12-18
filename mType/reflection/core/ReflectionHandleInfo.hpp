#pragma once

#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include "MirrorRecords.hpp"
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

    // MYT-542: member handles are mirror records keyed by their declaring
    // class (MirrorRecords.hpp); the old names stay for the natives.
    using FieldHandleInfo = FieldMirror;
    using MethodHandleInfo = MethodMirror;
    using ConstructorHandleInfo = ConstructorMirror;

    /**
     * @brief Information associated with an annotation handle
     *
     * MYT-540: ownerClassHandle is the class whose declaration (or member)
     * carries the annotation, so unloading that class drops the handle;
     * 0 for an annotation on an annotation definition.
     * MYT-543: `mirror` is the canonical Annotation object (see FieldMirror).
     * MYT-554: `object` is its Annotation.toObject() instance, built on first
     * use and kept, so repeated calls return the same object.
     */
    struct AnnotationHandleInfo
    {
        std::shared_ptr<ast::nodes::annotations::AnnotationNode> annotation;
        std::string annotationName;
        int64_t ownerClassHandle = 0;
        value::Value mirror;
        value::Value object;
    };
}
