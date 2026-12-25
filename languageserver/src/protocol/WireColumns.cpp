#include "WireColumns.hpp"

#include "../DocumentManager.hpp"
#include "../utils/FileText.hpp"
#include "../utils/UriUtils.hpp"

#include <vector>

namespace mtype::lsp {

namespace {

using Object = json::object_t;

bool isPosition(const Object& members) {
    if (members.size() != 2) return false;
    const auto line = members.find("line");
    const auto character = members.find("character");
    return line != members.end() && line->second.is_number_integer()
        && character != members.end() && character->second.is_number_integer();
}

// The string member `key` of `value`, null when there is none.
const std::string* textMember(const json& value, const char* key) {
    if (!value.is_object()) return nullptr;
    const auto member = value.find(key);
    return member == value.end() ? nullptr : member->get_ptr<const std::string*>();
}

} // namespace

std::string WireColumns::documentOf(const json& params) {
    if (!params.is_object()) return "";
    for (const char* key : {"textDocument", "item"}) {
        const auto member = params.find(key);
        if (member == params.end()) continue;
        if (const auto* uri = textMember(*member, "uri")) return *uri;
    }
    return "";
}

void WireColumns::receive(json& message, const std::string& uri) {
    convert(message, uri, Unit::Byte);
}

void WireColumns::send(json& message, const std::string& uri) {
    convert(message, uri, Unit::Utf16);
}

void WireColumns::convert(json& message, const std::string& uri, Unit to) {
    struct Part {
        json* value;
        const std::string* uri;  // of the document its positions are in
    };
    // Not by recursion: how deep a request is nested is up to the client.
    std::vector<Part> ahead{{&message, &uri}};
    const auto add = [&ahead](json& value, const std::string& in) {
        if (value.is_structured()) ahead.push_back({&value, &in});
    };
    while (!ahead.empty()) {
        const Part part = ahead.back();
        ahead.pop_back();
        if (part.value->is_array()) {
            for (auto& item : *part.value) add(item, *part.uri);
            continue;
        }
        auto* members = part.value->get_ptr<Object*>();
        if (!members) continue;
        if (isPosition(*members)) {
            convertPosition(*part.value, *part.uri, to);
            continue;
        }
        const auto* own = textMember(*part.value, "uri");
        const std::string& around = own ? *own : *part.uri;
        for (auto& [key, member] : *members) {
            if (auto* edits = key == "changes" ? member.get_ptr<Object*>() : nullptr) {
                for (auto& [file, ofFile] : *edits) add(ofFile, file);
                continue;
            }
            // The ranges of an incoming call are in the caller's document.
            const auto caller = key == "fromRanges" ? members->find("from") : members->end();
            const auto* callerUri = caller == members->end() ? nullptr : textMember(caller->second, "uri");
            add(member, callerUri ? *callerUri : around);
        }
    }
}

void WireColumns::convertPosition(json& position, const std::string& uri, Unit to) {
    const auto place = position.get<Position>();
    if (place.character <= 0) return;  // the same in both, or the client's mistake
    if (const auto* text = textOf(uri)) {
        position = to == Unit::Byte ? text->fromUtf16(place) : text->toUtf16(place);
    }
}

const utils::TokenOffsets* WireColumns::textOf(const std::string& uri) {
    if (uri.empty()) return nullptr;
    if (const auto* doc = documents_.getDocument(uri)) return doc->tokenOffsets ? &*doc->tokenOffsets : nullptr;
    auto& file = closedFiles_[uri];
    if (!file) {
        std::string text;  // stays empty when there is no such file
        utils::readFileText(UriUtils::uriToFilePath(uri), text);
        file.reset(new ClosedFile{std::move(text)});
    }
    return &file->offsets;
}

} // namespace mtype::lsp
