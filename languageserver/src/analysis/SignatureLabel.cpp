#include "SignatureLabel.hpp"

#include "MemberHits.hpp"

#include "../../../mType/ast/AccessModifier.hpp"
#include "../../../mType/environment/registry/ConstructorDefinition.hpp"
#include "../../../mType/environment/registry/FunctionDefinition.hpp"
#include "../../../mType/environment/registry/MethodDefinition.hpp"

namespace mtype::lsp::analysis
{
    SignatureLabelBuilder& SignatureLabelBuilder::append(std::string_view text)
    {
        label_.text.append(text);
        return *this;
    }

    SignatureLabelBuilder& SignatureLabelBuilder::param(std::string_view type, std::string_view name)
    {
        if (!label_.params.empty()) label_.text += ", ";
        const std::size_t start = label_.text.size();
        label_.text.append(type);
        label_.text += ' ';
        label_.text.append(name);
        label_.params.emplace_back(start, label_.text.size());
        return *this;
    }

    SignatureLabel SignatureLabelBuilder::build()
    {
        return std::move(label_);
    }

    std::string renderValueTypeName(value::ValueType vt, const std::string& className)
    {
        switch (vt) {
            case value::ValueType::INT: return "int";
            case value::ValueType::FLOAT: return "float";
            case value::ValueType::BOOL: return "bool";
            case value::ValueType::STRING: return "string";
            case value::ValueType::VOID: return "void";
            case value::ValueType::OBJECT:
                return className.empty() ? "object" : className;
            case value::ValueType::LAMBDA: return "lambda";
            case value::ValueType::ARRAY:
                return className.empty() ? "array" : className;
            case value::ValueType::NULL_TYPE: return "null";
            default: return "unknown";
        }
    }

    SignatureLabel functionSignatureLabel(const runtimeTypes::global::FunctionDefinition& fn)
    {
        SignatureLabelBuilder b;
        if (fn.getIsAsync()) b.append("async ");
        b.append("function ").append(fn.getName()).append("(");
        for (const auto& [name, type] : fn.getParameters()) b.param(type.toString(), name);
        b.append(") : ").append(renderValueTypeName(fn.getReturnType(), fn.getReturnClassName()));
        return b.build();
    }

    SignatureLabel functionSignatureLabel(std::string_view name, const std::vector<std::string>& typeParameters,
                                          const std::vector<std::pair<std::string, std::string>>& params,
                                          std::string_view returnType)
    {
        SignatureLabelBuilder b;
        b.append("function ");
        for (size_t i = 0; i < typeParameters.size(); ++i) b.append(i == 0 ? "<" : ", ").append(typeParameters[i]);
        if (!typeParameters.empty()) b.append("> ");
        b.append(name).append("(");
        for (const auto& [type, paramName] : params) b.param(type, paramName);
        b.append(") : ").append(returnType);
        return b.build();
    }

    SignatureLabel constructorSignatureLabel(const std::string& className,
                                             const runtimeTypes::klass::ConstructorDefinition& ctor)
    {
        SignatureLabelBuilder b;
        b.append(ast::accessModifierToString(ctor.getAccessModifier())).append(" ");
        b.append(className).append("(");
        for (const auto& [name, type] : ctor.getParametersWithTypes()) b.param(type.toString(), name);
        b.append(")");
        return b.build();
    }

    SignatureLabel methodSignatureLabel(const MethodHit& hit)
    {
        SignatureLabelBuilder b;
        b.append(ast::accessModifierToString(hit.access)).append(" ");
        if (hit.isStatic) b.append("static ");
        if (hit.method) {
            if (hit.method->getIsAsync()) b.append("async ");
            if (hit.method->isAbstract()) b.append("abstract ");
            if (hit.method->isFinal()) b.append("final ");
        }
        b.append(hit.owner).append("::").append(hit.name).append("(");
        for (const auto& [name, type] : hit.params) b.param(type, name);
        b.append(")");
        if (!hit.returnType.empty()) b.append(" : ").append(hit.returnType);
        return b.build();
    }
}
