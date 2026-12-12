#pragma once

#include "LSPTypes.hpp"

#include <optional>
#include <string>

namespace mtype::lsp {

// MYT-435 — `textDocument/prepareTypeHierarchy` returns TypeHierarchyItem[];
// `typeHierarchy/supertypes` and `typeHierarchy/subtypes` take one back.
// Same shape as CallHierarchyItem: `data` is an opaque identity blob the
// client echoes back, `{kind, name, uri}` of the type, so the server finds
// the same declaration again even when several files declare the name.
struct TypeHierarchyItem {
    std::string name;
    SymbolKind kind = SymbolKind::Class;
    std::optional<std::string> detail;
    std::string uri;
    Range range;
    Range selectionRange;
    std::optional<json> data;

    json toJson() const {
        json j = {
            {"name", name},
            {"kind", static_cast<int>(kind)},
            {"uri", uri},
            {"range", range},
            {"selectionRange", selectionRange}
        };
        if (detail) j["detail"] = *detail;
        if (data) j["data"] = *data;
        return j;
    }
};

inline void from_json(const json& j, TypeHierarchyItem& item) {
    j.at("name").get_to(item.name);
    item.kind = static_cast<SymbolKind>(j.at("kind").get<int>());
    if (j.contains("detail") && j.at("detail").is_string()) {
        item.detail = j.at("detail").get<std::string>();
    }
    j.at("uri").get_to(item.uri);
    j.at("range").get_to(item.range);
    j.at("selectionRange").get_to(item.selectionRange);
    if (j.contains("data")) {
        item.data = j.at("data");
    }
}

} // namespace mtype::lsp
