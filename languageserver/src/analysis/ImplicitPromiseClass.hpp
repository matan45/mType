#pragma once

#include <memory>

namespace runtimeTypes::klass { class ClassDefinition; }

namespace mtype::lsp::analysis
{
    inline constexpr const char* kPromiseClassName = "Promise";

    // MYT-724 — the built-in `Promise<T>` of async functions, which no registry
    // holds. It declares nothing and has no `extends`, so a promise receiver
    // offers Object's methods, as the compiler resolves them
    // (mType/types/BuiltinPromise). TypeHierarchy falls back to it under the
    // same contract as implicitObjectClass(): a declared Promise wins.
    std::shared_ptr<const runtimeTypes::klass::ClassDefinition> implicitPromiseClass();
}
