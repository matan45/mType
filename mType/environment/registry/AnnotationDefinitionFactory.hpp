#pragma once

#include "AnnotationDefinition.hpp"
#include "AnnotationParamSchema.hpp"
#include "../../ast/nodes/annotations/AnnotationDeclarationNode.hpp"

#include <memory>
#include <utility>

namespace runtimeTypes::klass
{
    /// The runtime form of a user-declared `annotation Foo { ... }`: its
    /// ordered parameter schema plus the meta-annotations applied to it.
    /// Shared by the compiler (BytecodeCompiler::visitAnnotationDeclarationNode)
    /// and the language server's symbol registration (MYT-533), so both
    /// register the same definition. Header-only: the language server links
    /// an explicit list of engine sources.
    inline std::shared_ptr<AnnotationDefinition> annotationDefinitionOf(
        const ast::nodes::annotations::AnnotationDeclarationNode& node)
    {
        auto def = std::make_shared<AnnotationDefinition>(node.getName(), false);
        for (const auto& declParam : node.getParams())
        {
            AnnotationParamSchema schema;
            schema.name          = declParam.name;
            schema.declaredType  = declParam.declaredType;
            schema.defaultValue  = declParam.defaultValue;
            schema.nullable      = declParam.nullable;
            schema.isArray       = declParam.isArray;
            def->addParam(std::move(schema));
        }
        for (const auto& meta : node.getMetaAnnotations())
        {
            if (meta) def->addMetaAnnotation(meta);
        }
        return def;
    }
}
