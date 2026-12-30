#pragma once

#include "../ast/nodes/annotations/AnnotationNode.hpp"
#include "../environment/registry/AnnotationDefinition.hpp"
#include "../value/ObjectInstance.hpp"
#include <functional>
#include <memory>
#include <string>

namespace reflection
{
    /// Builds the synthetic ClassDefinition behind Annotation.toObject()
    /// (MYT-554): each AnnotationDefinition gets one synthetic class whose
    /// public final fields mirror the parameter schema, and an instance is
    /// populated from an AnnotationNode's typed values, defaults filled in.
    class AnnotationInstanceFactory
    {
    public:
        /// The Class mirror a Class-valued parameter names.
        using ClassResolver = std::function<value::Value(const std::string&)>;

        /// Returns (or lazily creates and caches) the synthetic ClassDefinition
        /// associated with `def`. Field names and declared types follow the
        /// parameter schema: int, float, bool, string, Class and their arrays;
        /// a parameter declared nullable is a `?` field.
        static std::shared_ptr<runtimeTypes::klass::ClassDefinition>
            getOrCreateSyntheticClass(std::shared_ptr<runtimeTypes::klass::AnnotationDefinition> def);

        /// Builds a fresh ObjectInstance of the synthetic class and populates
        /// each field from the annotation's typed parameters, or the
        /// parameter's default. Class-valued parameters become the mirrors
        /// `resolveClass` returns (a Class, or a Class[]).
        static std::shared_ptr<runtimeTypes::klass::ObjectInstance>
            buildInstance(std::shared_ptr<runtimeTypes::klass::AnnotationDefinition> def,
                          std::shared_ptr<ast::nodes::annotations::AnnotationNode> annotation,
                          const ClassResolver& resolveClass);
    };
}
