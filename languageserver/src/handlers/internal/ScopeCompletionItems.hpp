#pragma once

#include <vector>

#include "../../utils/LSPTypes.hpp"

namespace mtype::lsp::analysis { struct CompletionScope; }

namespace mtype::lsp::internal
{
    // MYT-427 — one Variable item per visible binding of `scope` (shadowed
    // bindings left out), innermost first. `detail` is the declared or
    // inferred type ("Dog", "List<Int>", "int[]", "Dog?"), else "parameter" /
    // "variable" when the type is unknown — the code-editor shows `detail`
    // next to the label and ignores labelDetails. No resolve `data`: there is
    // nothing more to fetch for a local.
    std::vector<CompletionItem> scopeBindingItems(const analysis::CompletionScope& scope);
}
