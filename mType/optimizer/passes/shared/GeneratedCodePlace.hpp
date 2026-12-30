#pragma once

#include "../../../ast/nodes/annotations/AnnotationNode.hpp"
#include "../../../ast/nodes/classes/ClassNode.hpp"
#include "../../../ast/nodes/classes/FieldNode.hpp"
#include "../../../errors/SourceLocation.hpp"

#include <initializer_list>
#include <string>

namespace optimizer::passes::shared
{
    // MYT-743: the place a generated member is reported at: the field it is for,
    // else the annotation that asked for it, else the class. The language server
    // turns places off, it takes a node without one for generated code (see
    // TypeGraphExtractor).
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

        // Of a member for one field: its `annotation`, else the field, whose
        // type or name is what can be wrong about the member.
        errors::SourceLocation of(const ast::FieldNode& field, const char* annotation) const
        {
            if (!positioned) return errors::SourceLocation();
            for (const auto& own : field.getAnnotations())
            {
                if (own && own->getName() == annotation) return own->getLocation();
            }
            return field.getLocation();
        }

    private:
        bool positioned;
    };
}
