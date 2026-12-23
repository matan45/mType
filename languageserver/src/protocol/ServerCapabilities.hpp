#pragma once

#include <nlohmann/json.hpp>

namespace mtype::lsp {

// The `capabilities` of the initialize response. ProtocolTestSuite holds the
// exact expected value.
nlohmann::json serverCapabilities();

} // namespace mtype::lsp
