#include "InterfaceMetadataBuilder.hpp"
#include "AnnotationRetention.hpp"
#include "TypeParameterFacts.hpp"
#include "../../../ast/nodes/classes/InterfaceNode.hpp"
#include "../../../ast/nodes/functions/FunctionNode.hpp"
#include "../../../environment/registry/DefinitionOrigin.hpp"
#include "../../../types/RecordedType.hpp"
#include "../../../types/TypeConversionBridge.hpp"

namespace vm::compiler::registration
{
    namespace
    {
        using Metadata = bytecode::BytecodeProgram;

        // The value type recorded for a parameter without a named type.
        value::ValueType recordedValueType(const std::shared_ptr<ast::GenericType>& genType)
        {
            if (!genType) return value::ValueType::VOID;
            auto uType = ::types::TypeConversionBridge::toUnifiedType(genType);
            return uType->isGenericParameter() ? value::ValueType::OBJECT : uType->toValueType();
        }

        Metadata::InterfaceMethodSignature methodSignature(const ast::nodes::functions::FunctionNode& funcNode,
                                                           const std::shared_ptr<environment::Environment>& environment)
        {
            Metadata::InterfaceMethodSignature sig;
            sig.name = funcNode.getName();
            // MYT-612: declared types ("Box"), not value types ("object").
            sig.returnType = ::types::RecordedType::of(funcNode.getGenericReturnType().get(), funcNode.getReturnType());
            // MYT-611 (.mtc v16): the declared `?` of the return type.
            sig.returnNullable = funcNode.getGenericReturnType() && funcNode.getGenericReturnType()->isNullable();

            for (const auto& [paramName, genType] : funcNode.getGenericParameters()) {
                sig.parameterTypes.push_back(::types::RecordedType::of(genType.get(), recordedValueType(genType)));
                sig.parameterNames.push_back(paramName);
                // MYT-615 (.mtc v17): the declared `?` of the parameter.
                sig.parameterNullable.push_back(genType && genType->isNullable());
            }

            // MYT-545 (.mtc v19): bounds beside the type-parameter names.
            recordTypeParameters(funcNode.getGenericTypeParameters(), sig.genericTypeParameters,
                                 sig.genericTypeParameterBounds);

            // MYT-651 (.mtc v20): async, the retained method annotations and
            // each parameter's (SOURCE retention dropped, as for class methods).
            sig.isAsync = funcNode.getIsAsync();
            sig.annotations = retainedAnnotationData(funcNode.getAnnotations(), environment);
            sig.parameterAnnotations = retainedParameterAnnotationData(
                funcNode.getParameterAnnotations(), sig.parameterNames.size(), environment);
            return sig;
        }
    }

    Metadata::InterfaceMetadata interfaceMetadata(const ast::nodes::classes::InterfaceNode& interfaceNode,
                                                  const std::shared_ptr<environment::Environment>& environment)
    {
        Metadata::InterfaceMetadata meta;
        meta.name = interfaceNode.getName();
        meta.isFinal = interfaceNode.isFinal();
        for (const auto& param : interfaceNode.getGenericParameters()) {
            meta.genericParameters.push_back(param.name);
            meta.genericParameterBounds.push_back(param.constraints);  // MYT-545 (.mtc v19)
        }
        meta.extendsInterfaces = interfaceNode.getExtendedInterfaces();

        for (const auto& method : interfaceNode.getMethods()) {
            if (auto* funcNode = dynamic_cast<ast::nodes::functions::FunctionNode*>(method.get())) {
                meta.methods.push_back(methodSignature(*funcNode, environment));
            }
        }

        // MYT-545 (.mtc v19): retained annotations, SOURCE retention dropped.
        meta.annotations = retainedAnnotationData(interfaceNode.getAnnotations(), environment);
        meta.sourceFile = runtimeTypes::klass::DefinitionOrigin::normalizePath(interfaceNode.getLocation().getFilename());
        return meta;
    }
}
