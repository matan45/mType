#pragma once

#include <functional>
#include <iosfwd>
#include <string>
#include <vector>
#include "../utils/LSPTypes.hpp"

namespace mtype::lsp {

// Computes the items for one textDocument/completion request.
using CompletionProvider =
    std::function<std::vector<CompletionItem>(const std::string& uri, const Position& position)>;

/**
 * The result of a textDocument/completion request: always a JSON array, so
 * the client always gets an answer (MYT-424). Malformed params, a negative
 * position or any exception thrown by `complete` yields `[]`, and the failure
 * is reported on `log` as `[mtype-lsp] textDocument/completion failed: ...`.
 *
 * Params are read with `.at()` only: const `operator[]` on a missing key is an
 * assertion in nlohmann::json (undefined behaviour in Release builds), which
 * no try/catch can recover from.
 */
json completionResponse(const json& params, const CompletionProvider& complete, std::ostream& log);

} // namespace mtype::lsp
