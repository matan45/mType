#pragma once

#include <vector>
#include <nlohmann/json.hpp>

namespace mtype::lsp {

// The items' toJson() results as a JSON array, [] for none.
template <typename Item>
nlohmann::json toJsonArray(const std::vector<Item>& items)
{
    nlohmann::json result = nlohmann::json::array();
    for (const auto& item : items) result.push_back(item.toJson());
    return result;
}

} // namespace mtype::lsp
