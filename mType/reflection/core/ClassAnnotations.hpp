#pragma once

#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace ast::nodes::annotations
{
    class AnnotationNode;
}

namespace environment
{
    class Environment;
}

namespace runtimeTypes::klass
{
    class ClassDefinition;
}

namespace reflection
{
    class ReflectionContext;

    /// An annotation and the class handle whose declaration carries it.
    struct OwnedAnnotation
    {
        std::shared_ptr<ast::nodes::annotations::AnnotationNode> annotation;
        int64_t owner = 0;
    };

    /**
     * @brief MYT-554: the annotations of a class or interface handle, with
     * @Inherited honoured along the superclass chain (as Java does)
     *
     * A class's own annotations come first, in declaration order. Then each
     * superclass's, nearest first: only an annotation whose declaration
     * carries @Inherited and whose name was not collected yet, so a class's
     * own annotation hides an inherited one of the same type. Interfaces and
     * members never inherit. With `declaredOnly` only the class's own are
     * returned (Class.getDeclaredAnnotations()).
     *
     * Each annotation's owner is the class that declares it, so unloading
     * that class (not a subclass) drops the annotation's handle.
     */
    class ClassAnnotations
    {
    public:
        static std::vector<OwnedAnnotation> collect(ReflectionContext& context,
                                                    const std::shared_ptr<environment::Environment>& env,
                                                    int64_t classHandle, bool declaredOnly);

        static std::optional<OwnedAnnotation> find(ReflectionContext& context,
                                                   const std::shared_ptr<environment::Environment>& env,
                                                   int64_t classHandle, const std::string& name, bool declaredOnly);

        /// MYT-556: Class.hasAnnotation(name) of a class definition, without
        /// minting handles (ProgramCatalog's filter): its own annotation, or
        /// an @Inherited one a superclass carries.
        static bool carries(const std::shared_ptr<environment::Environment>& env,
                            const runtimeTypes::klass::ClassDefinition& classDef, const std::string& name);
    };
}
