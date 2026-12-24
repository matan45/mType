#pragma once

#include "../../../ast/nodes/annotations/AnnotationNode.hpp"
#include "../../../ast/nodes/classes/ClassNode.hpp"
#include "../../../ast/nodes/classes/FieldNode.hpp"
#include "../../../errors/SourceLocation.hpp"

#include <initializer_list>
#include <string>

namespace optimizer::passes::shared
{
    // MYT-743: the place a generated member is reported at: the annotation that
    // asked for it, else the class. The language server turns places off, it
    // takes a node without one for generated code (see TypeGraphExtractor).
    class GeneratedCodePlace
    {
    public:
        explicit GeneratedCodePlace(bool positioned) : positioned(positioned) {}

        // The first of `annotations` the class carries.
        errors::SourceLocation of(const ast::ClassNode& owner,
                                  std::initializer_list<const char*> annotations) const
        {
            if (!positioned) return errors::SourceLocation();
            for (const char* name : annotations)
            {
                if (const auto annotation = owner.getAnnotation(name)) return annotation->getLocation();
            }
            return owner.getLocation();
        }

        // An annotation on the field itself wins over one on its class.
        errors::SourceLocation of(const ast::FieldNode& field, const ast::ClassNode& owner,
                                  std::initializer_list<const char*> annotations) const
        {
            for (const auto& annotation : field.getAnnotations())
            {
                if (positioned && annotation && annotation->getName() == *annotations.begin())
                {
                    return annotation->getLocation();
                }
            }
            return of(owner, annotations);
        }

    private:
        bool positioned;
    };
}
