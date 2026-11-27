#pragma once

#include "../../../mType/types/UnifiedType.hpp"
#include "../../../mType/value/ParameterType.hpp"

#include <string>
#include <unordered_map>

namespace ast { class GenericType; }

namespace mtype::lsp::analysis
{
    // MYT-496 — the LSP's single type-spelling <-> UnifiedType bridge.
    //
    // The LSP keys everything by display spelling ("Box<Int>", "Foo[]",
    // "Map<String, List<Int>>?"). Before MYT-496 both the receiver side
    // (ReceiverTypeResolver) and the declaration side
    // (SymbolRegistrationVisitor) cut spellings at the first '<', so a
    // receiver's own generic arguments and every nested argument were lost.
    // Everything that turns a spelling into a UnifiedType goes through here
    // so both sides keep the same shape (interface-conformance diagnostics
    // compare them by toString()).
    //
    // Names — class, interface, generic parameter and primitive alike —
    // become `UnifiedType::classType(name, args)`: the LSP convention
    // (TypeHierarchy and MemberHits work on display strings, so the kind is
    // irrelevant there). Arrays become `arrayOf`, a trailing `?` nullable.

    // "" or a malformed spelling (unbalanced or stray brackets, e.g.
    // "Box<Int") yields nullptr.
    ::types::UnifiedTypePtr unifiedTypeFromTypeName(const std::string& typeName);

    // A declared AST type, via its full spelling (GenericType::toString()
    // renders `Array<X>` as `X[]` and keeps `?`). Falls back to the bare
    // base name when the spelling doesn't parse; nullptr for a null type.
    ::types::UnifiedTypePtr unifiedTypeOf(const ast::GenericType* type);

    // ParameterType for a declared parameter: primitives keep their
    // ValueType, arrays use forArray("Foo[]"), anything else
    // forClass("Box<Int>"); `?` sets `nullable`. VOID for a null type.
    value::ParameterType parameterTypeOf(const ast::GenericType* type);

    // `type->toString()`, or "" for null.
    std::string typeNameOf(const ::types::UnifiedTypePtr& type);

    // True for "Foo[]", "Box<Int>[]", "int[][]?" — an array at top level.
    bool isArrayTypeName(const std::string& typeName);

    // Replaces bare names found in `typeArgs` (generic parameter -> concrete
    // spelling), recursing through array elements and type arguments, and
    // keeping nullability. Identity when `typeArgs` is empty.
    ::types::UnifiedTypePtr substituteTypeArgs(
        const ::types::UnifiedTypePtr& type,
        const std::unordered_map<std::string, std::string>& typeArgs);
}
