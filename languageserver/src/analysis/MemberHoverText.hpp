#pragma once

#include "MemberHits.hpp"

#include <string>

namespace mtype::lsp::analysis
{
    class TypeHierarchy;
    struct MemberTarget;

    // MYT-496 — hover text for members, rendered from MethodHit / FieldHit so
    // the types shown are the SUBSTITUTED ones (`IntBox::get` reached through
    // `extends Box<Int>`, or a `Box<Int>` receiver, shows `: Int`, matching
    // the completion detail) instead of the raw declaration's `T`.

    // `<access> [static ][async ][abstract ][final ]Owner::name(Type p, ...) : Ret`
    // (no ` : Ret` when the return type is unknown).
    std::string formatMethodHover(const MethodHit& hit);

    // `<access> [static ][final ]Owner::name : Type`
    std::string formatFieldHover(const FieldHit& hit);

    // Every overload the target names (its own scope first, then the other
    // one), or the field — field first for a field read. "" when none.
    std::string memberHover(const TypeHierarchy& hierarchy, const MemberTarget& target);
}
