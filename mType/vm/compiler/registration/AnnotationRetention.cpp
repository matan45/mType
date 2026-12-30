#include "AnnotationRetention.hpp"
#include <cstdint>
#include "../../../environment/registry/AnnotationDefinition.hpp"
#include "../../../ast/nodes/annotations/TypedAnnotationValue.hpp"

namespace vm::compiler::registration
{
    void populateAnnotationData(
        bytecode::BytecodeProgram::AnnotationData& out,
        const ast::nodes::annotations::AnnotationNode& node)
    {
        using ast::nodes::annotations::AnnotationValueType;
        out.name = node.getName();
        out.location = node.getLocation();
        for (const auto& key : node.getKeyOrder())
        {
            const auto* v = node.getTypedParameter(key);
            if (!v) continue;
            bytecode::BytecodeProgram::TypedAnnotationArg arg;
            arg.key = key;
            arg.valueType = static_cast<uint8_t>(v->getType());
            switch (v->getType())
            {
            case AnnotationValueType::INT:         arg.intVal    = v->asInt(); break;
            case AnnotationValueType::FLOAT:       arg.floatVal  = v->asFloat(); break;
            case AnnotationValueType::BOOL:        arg.boolVal   = v->asBool(); break;
            case AnnotationValueType::STRING:      arg.stringVal = v->asString(); break;
            case AnnotationValueType::CLASS_REF:   arg.stringVal = v->asClassRef(); break;
            case AnnotationValueType::CLASS_ARRAY: arg.arrayVal  = v->asClassArray(); break;
            case AnnotationValueType::INT_ARRAY:   arg.intArrayVal = v->asIntArray(); break;
            case AnnotationValueType::FLOAT_ARRAY: arg.floatArrayVal = v->asFloatArray(); break;
            case AnnotationValueType::BOOL_ARRAY:  arg.boolArrayVal = v->asBoolArray(); break;
            case AnnotationValueType::STRING_ARRAY:arg.stringArrayVal = v->asStringArray(); break;
            case AnnotationValueType::NULL_VALUE:  break;
            }
            out.typedArguments.push_back(std::move(arg));
        }
    }

    bool shouldRetainAnnotation(
        const ast::nodes::annotations::AnnotationNode& annotation,
        const std::shared_ptr<environment::Environment>& environment)
    {
        using ast::nodes::annotations::AnnotationValueType;

        if (!environment) return true;
        auto registry = environment->getAnnotationRegistry();
        if (!registry) return true;
        auto def = registry->findAnnotation(annotation.getName());
        if (!def) return true;
        auto retention = def->getMetaAnnotation("Retention");
        if (!retention) return true;

        for (const char* key : {"policy", "__positional__"})
        {
            if (const auto* v = retention->getTypedParameter(key))
            {
                return !(v->getType() == AnnotationValueType::CLASS_REF &&
                         v->asClassRef() == "SOURCE");
            }
        }
        return true;
    }

    std::vector<bytecode::BytecodeProgram::AnnotationData> retainedAnnotationData(
        const AnnotationNodeList& nodes,
        const std::shared_ptr<environment::Environment>& environment)
    {
        std::vector<bytecode::BytecodeProgram::AnnotationData> retained;
        for (const auto& annotationNode : nodes)
        {
            if (!annotationNode || !shouldRetainAnnotation(*annotationNode, environment)) continue;
            bytecode::BytecodeProgram::AnnotationData data;
            populateAnnotationData(data, *annotationNode);
            retained.push_back(std::move(data));
        }
        return retained;
    }

    std::vector<std::vector<bytecode::BytecodeProgram::AnnotationData>> retainedParameterAnnotationData(
        const std::vector<AnnotationNodeList>& perParameter, size_t parameterCount,
        const std::shared_ptr<environment::Environment>& environment)
    {
        std::vector<std::vector<bytecode::BytecodeProgram::AnnotationData>> result(parameterCount);
        for (size_t i = 0; i < parameterCount && i < perParameter.size(); ++i)
        {
            result[i] = retainedAnnotationData(perParameter[i], environment);
        }
        return result;
    }
}
