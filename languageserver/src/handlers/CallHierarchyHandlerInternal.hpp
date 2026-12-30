// Internal helpers for the items of the call hierarchy, shared by
// CallHierarchyHandler.cpp and CallHierarchyHandler_Calls.cpp. Not a public
// LSP header: do not include it from anywhere else.
#pragma once

#include "CallResolver.hpp"
#include "../utils/PathText.hpp"
#include "../utils/UriUtils.hpp"
#include "../../../mType/ast/nodes/classes/FieldNode.hpp"

#include <string>
#include <utility>
#include <vector>

namespace mtype::lsp::analysis { class WorkspaceSymbolIndex; }

namespace mtype::lsp::callhier {

inline constexpr const char* kConstructorKeyword = "constructor";

// MYT-756 — callers that nothing calls: a field, for the calls in its initial
// value, and a file, for those of its top-level code.
inline constexpr const char* kKindField = "field";
inline constexpr const char* kKindFile = "file";

// Identity key for grouping by (kind, className, name): overloads together.
inline std::string groupKey(const std::string& kind, const std::string& className,
                            const std::string& name) {
    return kind + "\x1f" + className + "\x1f" + name;
}

struct ItemId { std::string kind, className, name; };

inline ItemId extractId(const CallHierarchyItem& item) {
    ItemId id;
    if (!item.data) return id;
    const auto& d = *item.data;
    if (d.contains("kind") && d.at("kind").is_string()) id.kind = d.at("kind").get<std::string>();
    if (d.contains("className") && d.at("className").is_string()) id.className = d.at("className").get<std::string>();
    if (d.contains("name") && d.at("name").is_string()) id.name = d.at("name").get<std::string>();
    return id;
}

inline std::string withOverloads(std::string detail, std::size_t overloads) {
    if (overloads < 2) return detail;
    if (!detail.empty()) detail += " · ";
    return detail + std::to_string(overloads) + " overloads";
}

inline CallHierarchyItem makeItem(const Document& doc, SymbolKind kind, const ItemId& id, const Range& name,
                                  const std::string& detail) {
    CallHierarchyItem item;
    item.name = id.name.empty() ? id.className : id.name;
    item.kind = kind;
    item.uri = doc.uri;
    item.selectionRange = name;
    item.range = name;
    if (!detail.empty()) item.detail = detail;
    json data;
    data["kind"] = id.kind;
    data["className"] = id.className;
    data["name"] = id.name;
    item.data = std::move(data);
    return item;
}

// Each at `location`: that of any overload.
inline CallHierarchyItem itemForFunction(const Document& doc, const std::string& name,
                                         const ::errors::SourceLocation& location) {
    return makeItem(doc, SymbolKind::Function, {kKindFunction, "", name}, nameTokenRange(&doc, location, name),
                    withOverloads("", collectFunctionsByName(&doc, name).size()));
}

inline CallHierarchyItem itemForMethod(const Document& doc, const TypeNode& type, const MethodDecl& method) {
    return makeItem(doc, SymbolKind::Method, {kKindMethod, type.name(), method.name},
                    nameTokenRange(&doc, method.location, method.name),
                    withOverloads(type.name() + (method.isStatic ? " · static" : ""),
                                  collectMethodsByName(type, method.name).size()));
}

inline CallHierarchyItem itemForConstructor(const Document& doc, const TypeNode& type,
                                            const ::errors::SourceLocation& location) {
    return makeItem(doc, SymbolKind::Constructor, {kKindConstructor, type.name(), ""},
                    nameTokenRange(&doc, location, kConstructorKeyword),
                    withOverloads(kConstructorKeyword, collectConstructors(type).size()));
}

inline CallHierarchyItem itemForField(const Document& doc, const TypeNode& type, const nc::FieldNode& field) {
    return makeItem(doc, SymbolKind::Field, {kKindField, type.name(), field.getName()},
                    nameTokenRange(&doc, field.getLocation(), field.getName()),
                    type.name() + (field.getIsStatic() ? " · static" : ""));
}

inline std::string fileNameOf(const Document& doc) {
    return PathText::toUtf8(PathText::toPath(UriUtils::uriToFilePath(doc.uri)).filename());
}

// At the start of the file.
inline CallHierarchyItem itemForFile(const Document& doc) {
    return makeItem(doc, SymbolKind::File, {kKindFile, "", fileNameOf(doc)}, Range{}, "");
}

// The items of what `calls` in `doc` mean, in their order, each with the ranges
// of its calls. Loads the files that declare them. (CallHierarchyHandler_Calls.cpp)
std::vector<CallHierarchyOutgoingCall> calledItems(const Document& doc, const std::vector<AstPath>& calls,
                                                   DocumentManager& documents,
                                                   const analysis::WorkspaceSymbolIndex* index);

} // namespace mtype::lsp::callhier
