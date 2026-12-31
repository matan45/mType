#pragma once

#include "../../../mType/value/ValueType.hpp"

#include <cstddef>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace runtimeTypes::global
{
    class FunctionDefinition;
}

namespace runtimeTypes::klass
{
    class ConstructorDefinition;
}

namespace mtype::lsp::analysis
{
    struct MethodHit;

    // MYT-429 — the one-line signature of a callable, as hover shows it, plus
    // where each parameter's `Type name` sits in that line. Hover uses `text`;
    // signature help also sends `params` as the LSP [start, end] parameter
    // labels (MYT-430). Offsets are byte offsets into `text`; they equal the
    // LSP's UTF-16 offsets because identifiers and type names are ASCII.
    struct SignatureLabel
    {
        std::string text;
        std::vector<std::pair<std::size_t, std::size_t>> params;  // [start, end)
    };

    // Appends the pieces of a label and records each parameter's span.
    // `param` writes `Type name`, preceded by ", " after the first one.
    class SignatureLabelBuilder
    {
    public:
        SignatureLabelBuilder& append(std::string_view text);
        SignatureLabelBuilder& param(std::string_view type, std::string_view name);
        SignatureLabel build();

    private:
        SignatureLabel label_;
    };

    // The display name of a value type (`int`, `string`, a class name, ...).
    std::string renderValueTypeName(value::ValueType vt, const std::string& className);

    // `[async ]function name(Type a, Type b) : Ret`
    SignatureLabel functionSignatureLabel(const runtimeTypes::global::FunctionDefinition& fn);

    // A function known only by its spelling (the native builtins, which have
    // no FunctionDefinition): `function name(Type a) : Ret`. `params` holds
    // (type, name) pairs.
    SignatureLabel functionSignatureLabel(std::string_view name, const std::vector<std::string>& typeParameters,
                                          const std::vector<std::pair<std::string, std::string>>& params,
                                          std::string_view returnType);

    // `<access> ClassName(Type a)`
    SignatureLabel constructorSignatureLabel(const std::string& className,
                                             const runtimeTypes::klass::ConstructorDefinition& ctor);

    // `<access> [static ][async ][abstract ][final ]Owner::name(Type a) : Ret`
    // (no ` : Ret` when the return type is unknown). Types are the hit's
    // substituted display types.
    SignatureLabel methodSignatureLabel(const MethodHit& hit);
}
