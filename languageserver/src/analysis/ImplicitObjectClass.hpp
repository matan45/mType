#pragma once

#include <memory>

namespace runtimeTypes::klass { class ClassDefinition; }

namespace mtype::lsp::analysis
{
    inline constexpr const char* kObjectClassName = "Object";

    // MYT-425 — the implicit root every class inherits from. The LSP links a
    // no-op ObjectClassBootstrap stub, so no `Object` is ever registered;
    // TypeHierarchy falls back to this immutable definition instead of
    // registering one (which would surface `Object` in every registry-wide
    // iteration — type completions, rename, import copying).
    //
    // Mirrors mType/environment/registry/builtin/ObjectClassBootstrap.cpp:
    // toString(): string, equals(Object other): bool, hashCode(): int,
    // getClass(): Class — all PUBLIC instance methods. Unlike the engine's
    // bootstrap these carry NO leading `this` parameter, matching the shape
    // SymbolRegistrationVisitor gives every LSP-built MethodDefinition.
    //
    // Built once (function-local static); never mutated, so it is safe to
    // share across documents.
    std::shared_ptr<const runtimeTypes::klass::ClassDefinition> implicitObjectClass();
}
