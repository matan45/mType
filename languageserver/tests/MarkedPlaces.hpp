#pragma once

#include "../src/handlers/ReferencesHandler.hpp"
#include "../src/handlers/RenameHandler.hpp"
#include "NavigationFixture.hpp"

#include <algorithm>
#include <cstddef>
#include <map>
#include <string>
#include <vector>

namespace mtype::lsp::test {

using Files = std::map<std::string, std::string>;

struct Place {
    std::string file;
    Position at;
};

// In the sources of these tests a comment behind each use of a name says what
// it means: `n/*param*/`. The places by that comment.
inline std::map<std::string, std::vector<Place>> markedPlaces(const Files& files, const std::string& name) {
    std::map<std::string, std::vector<Place>> places;
    const std::string mark = name + "/*";
    for (const auto& [file, text] : files) {
        for (std::size_t at = text.find(mark); at != std::string::npos; at = text.find(mark, at + 1)) {
            const std::size_t meaning = at + mark.size();
            const auto line = static_cast<int>(std::count(text.begin(), text.begin() + static_cast<std::ptrdiff_t>(at), '\n'));
            const std::size_t lineStart = text.rfind('\n', at) + 1;  // npos + 1 is 0
            places[text.substr(meaning, text.find("*/", meaning) - meaning)].push_back(
                {file, {line, static_cast<int>(at - lineStart)}});
        }
    }
    return places;
}

inline std::string spelled(const std::string& uri, const Position& at) {
    return fileAndLine(uri, at.line) + ":" + std::to_string(at.character);
}

inline std::vector<std::string> found(NavigationFixture& f, const std::string& uri, const Position& at, bool isRename) {
    std::vector<std::string> places;
    if (!isRename) {
        for (const auto& ref : ReferencesHandler(&f.docMgr, f.index).handleReferences(uri, at, true)) {
            places.push_back(spelled(ref.uri, ref.range.start));
        }
        return places;
    }
    const auto result = RenameHandler(&f.docMgr, f.index).rename(uri, at, newNameAt(f, uri, at));
    require(result.ok, "the rename from " + spelled(uri, at) + " failed: " + result.error);
    for (const auto& [file, edits] : result.edit.changes) {
        for (const auto& edit : edits) places.push_back(spelled(file, edit.range.start));
    }
    return places;
}

// From each of the places exactly all of them are found.
inline void requireFoundFromEach(const Files& files, const std::vector<Place>& places, bool isRename,
                                 const std::string& meaning) {
    std::vector<std::string> expected;
    for (const auto& place : places) expected.push_back(spelled(place.file, place.at));
    for (const auto& place : places) {
        NavigationFixture f;
        for (const auto& [file, text] : files) f.write(file, text);
        const std::string uri = f.open(place.file);
        const std::string what = std::string(isRename ? "rename" : "references") + " of '" + meaning + "' from ";
        requireSameSet(found(f, uri, place.at, isRename), expected, what + spelled(uri, place.at));
    }
}

// From each marked place exactly those with the same mark are found.
inline void requireByMeaning(const Files& files, const std::string& name, bool isRename) {
    for (const auto& [meaning, places] : markedPlaces(files, name)) requireFoundFromEach(files, places, isRename, meaning);
}

} // namespace mtype::lsp::test
