#include "LoadedAnnotations.hpp"
#include <cstddef>
#include <utility>
#include "../ast/nodes/annotations/AnnotationNode.hpp"
#include "../environment/Environment.hpp"
#include "../environment/registry/AnnotationDefinition.hpp"
#include "../environment/registry/AnnotationParamSchema.hpp"
#include "../environment/registry/AnnotationRegistry.hpp"
#include "../environment/registry/ClassDefinition.hpp"
#include "../environment/registry/ConstructorDefinition.hpp"
#include "../environment/registry/FieldDefinition.hpp"
#include "../environment/registry/InterfaceDefinition.hpp"
#include "../environment/registry/MethodDefinition.hpp"

namespace services
{
    namespace
    {
        using ast::nodes::annotations::AnnotationNode;
        using ast::nodes::annotations::AnnotationValueType;
        using ast::nodes::annotations::TypedAnnotationValue;
        using NodeList = std::vector<std::shared_ptr<AnnotationNode>>;

        NodeList nodes(const std::vector<vm::bytecode::BytecodeProgram::AnnotationData>& recorded)
        {
            NodeList result;
            result.reserve(recorded.size());
            for (const auto& data : recorded)
            {
                result.push_back(LoadedAnnotations::node(data));
            }
            return result;
        }

        TypedAnnotationValue defaultValue(const vm::bytecode::BytecodeProgram::AnnotationParamSchemaData& p)
        {
            switch (static_cast<AnnotationValueType>(p.defaultValueType))
            {
            case AnnotationValueType::INT:         return TypedAnnotationValue::makeInt(p.defaultInt);
            case AnnotationValueType::FLOAT:       return TypedAnnotationValue::makeFloat(p.defaultFloat);
            case AnnotationValueType::BOOL:        return TypedAnnotationValue::makeBool(p.defaultBool);
            case AnnotationValueType::STRING:      return TypedAnnotationValue::makeString(p.defaultString);
            case AnnotationValueType::CLASS_REF:   return TypedAnnotationValue::makeClassRef(p.defaultString);
            case AnnotationValueType::CLASS_ARRAY: return TypedAnnotationValue::makeClassArray(p.defaultStringArray);
            case AnnotationValueType::INT_ARRAY:   return TypedAnnotationValue::makeIntArray(p.defaultIntArray);
            case AnnotationValueType::FLOAT_ARRAY: return TypedAnnotationValue::makeFloatArray(p.defaultFloatArray);
            case AnnotationValueType::BOOL_ARRAY:  return TypedAnnotationValue::makeBoolArray(p.defaultBoolArray);
            case AnnotationValueType::STRING_ARRAY:return TypedAnnotationValue::makeStringArray(p.defaultTextArray);
            case AnnotationValueType::NULL_VALUE:  return TypedAnnotationValue::makeNull();
            }
            return TypedAnnotationValue::makeNull();
        }
    }

    std::shared_ptr<AnnotationNode> LoadedAnnotations::node(const Program::AnnotationData& data)
    {
        auto result = std::make_shared<AnnotationNode>(data.name, data.location);
        for (const auto& arg : data.typedArguments)
        {
            TypedAnnotationValue v;
            switch (static_cast<AnnotationValueType>(arg.valueType))
            {
            case AnnotationValueType::INT:         v = TypedAnnotationValue::makeInt(arg.intVal); break;
            case AnnotationValueType::FLOAT:       v = TypedAnnotationValue::makeFloat(arg.floatVal); break;
            case AnnotationValueType::BOOL:        v = TypedAnnotationValue::makeBool(arg.boolVal); break;
            case AnnotationValueType::STRING:      v = TypedAnnotationValue::makeString(arg.stringVal); break;
            case AnnotationValueType::CLASS_REF:   v = TypedAnnotationValue::makeClassRef(arg.stringVal); break;
            case AnnotationValueType::CLASS_ARRAY: v = TypedAnnotationValue::makeClassArray(arg.arrayVal); break;
            case AnnotationValueType::INT_ARRAY:   v = TypedAnnotationValue::makeIntArray(arg.intArrayVal); break;
            case AnnotationValueType::FLOAT_ARRAY: v = TypedAnnotationValue::makeFloatArray(arg.floatArrayVal); break;
            case AnnotationValueType::BOOL_ARRAY:  v = TypedAnnotationValue::makeBoolArray(arg.boolArrayVal); break;
            case AnnotationValueType::STRING_ARRAY:v = TypedAnnotationValue::makeStringArray(arg.stringArrayVal); break;
            case AnnotationValueType::NULL_VALUE:  v = TypedAnnotationValue::makeNull(); break;
            }
            result->setTypedParameter(arg.key, std::move(v));
        }
        return result;
    }

    void LoadedAnnotations::registerDeclarations(environment::Environment& environment,
                                                 const std::vector<Program::AnnotationDeclData>& declarations)
    {
        auto annotationRegistry = environment.getAnnotationRegistry();
        if (!annotationRegistry) return;

        for (const auto& decl : declarations)
        {
            if (annotationRegistry->hasAnnotation(decl.name)) continue;
            auto def = std::make_shared<runtimeTypes::klass::AnnotationDefinition>(decl.name, false);
            for (const auto& p : decl.params)
            {
                runtimeTypes::klass::AnnotationParamSchema schema;
                schema.name         = p.name;
                schema.declaredType = static_cast<AnnotationValueType>(p.declaredType);
                schema.nullable     = p.nullable;
                schema.isArray      = p.isArray;
                if (p.hasDefault)
                {
                    schema.defaultValue = defaultValue(p);
                }
                def->addParam(std::move(schema));
            }
            // MYT-109: rebuild meta-annotation AST nodes from serialized form
            // so reflection / @Retention / @Target enforcement work after load.
            for (const auto& metaData : decl.metaAnnotations)
            {
                def->addMetaAnnotation(node(metaData));
            }
            annotationRegistry->registerAnnotation(decl.name, def);
        }
    }

    void LoadedAnnotations::applyClass(runtimeTypes::klass::ClassDefinition& classDef,
                                       const Program::ClassMetadata& metadata)
    {
        for (auto& annotation : nodes(metadata.annotations))  // MYT-108
        {
            classDef.addAnnotation(std::move(annotation));
        }
    }

    void LoadedAnnotations::applyInterface(runtimeTypes::klass::InterfaceDefinition& interfaceDef,
                                           const Program::InterfaceMetadata& metadata)
    {
        for (auto& annotation : nodes(metadata.annotations))  // MYT-545 (format v19)
        {
            interfaceDef.addAnnotation(std::move(annotation));
        }
    }

    void LoadedAnnotations::applyInterfaceMethod(runtimeTypes::klass::MethodSignature& signature,
                                                 const Program::InterfaceMethodSignature& metadata)
    {
        signature.annotations = nodes(metadata.annotations);
        signature.parameterAnnotations.clear();
        signature.parameterAnnotations.reserve(signature.parameters.size());
        for (size_t i = 0; i < signature.parameters.size(); ++i)
        {
            signature.parameterAnnotations.push_back(
                i < metadata.parameterAnnotations.size() ? nodes(metadata.parameterAnnotations[i]) : NodeList{});
        }
    }

    void LoadedAnnotations::applyField(runtimeTypes::klass::FieldDefinition& field, const Program::FieldMetadata& metadata)
    {
        for (auto& annotation : nodes(metadata.annotations))  // MYT-108
        {
            field.addAnnotation(std::move(annotation));
        }
    }

    void LoadedAnnotations::applyMethod(runtimeTypes::klass::MethodDefinition& method,
                                        const Program::MethodMetadata& metadata, bool isStatic)
    {
        for (auto& annotation : nodes(metadata.annotations))  // MYT-108
        {
            method.addAnnotation(std::move(annotation));
        }
        // MYT-110: per-parameter annotations, offset by the `this` slot.
        std::vector<NodeList> restored;
        restored.reserve(method.getParameters().size());
        if (!isStatic) restored.push_back({});
        for (const auto& perParam : metadata.parameterAnnotations)
        {
            restored.push_back(nodes(perParam));
        }
        method.setParameterAnnotations(std::move(restored));
    }

    void LoadedAnnotations::applyConstructor(runtimeTypes::klass::ConstructorDefinition& constructor,
                                             const Program::ConstructorMetadata& metadata)
    {
        for (auto& annotation : nodes(metadata.annotations))  // MYT-108
        {
            constructor.addAnnotation(std::move(annotation));
        }
        // MYT-110: per-parameter annotations (1:1 with the metadata).
        std::vector<NodeList> restored;
        restored.reserve(metadata.parameterAnnotations.size());
        for (const auto& perParam : metadata.parameterAnnotations)
        {
            restored.push_back(nodes(perParam));
        }
        constructor.setParameterAnnotations(std::move(restored));
    }
}
