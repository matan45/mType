#include "ProgramTypes.hpp"

#include "../DocumentManager.hpp"
#include "../analysis/NativeNames.hpp"
#include "../analysis/TypeGraphExtractor.hpp"
#include "../analysis/WorkspaceFileParser.hpp"
#include "../analysis/WorkspaceTypeGraph.hpp"
#include "../utils/FileText.hpp"
#include "../utils/UriUtils.hpp"

#include <algorithm>
#include <iterator>
#include <tuple>
#include <utility>

namespace mtype::lsp {

using analysis::TypeMemberKind;

const analysis::TypeMember* ProgramType::member(const std::string& name, TypeMemberKind kind) const {
    const auto it = std::find_if(facts.members.begin(), facts.members.end(), [&](const analysis::TypeMember& member) {
        return member.name == name && member.kind == kind;
    });
    return it != facts.members.end() ? &*it : nullptr;
}

bool ProgramType::isStatic(const std::string& method) const {
    return std::none_of(facts.members.begin(), facts.members.end(), [&](const analysis::TypeMember& member) {
        return member.name == method && member.kind == TypeMemberKind::Method && !member.isStatic;
    });
}

bool ProgramType::hasAnnotation(const std::string& name) const {
    const auto& annotations = facts.decl.annotations;
    return std::find(annotations.begin(), annotations.end(), name) != annotations.end();
}

std::vector<const ProgramType*> inOrder(const std::unordered_set<const ProgramType*>& types) {
    std::vector<const ProgramType*> all(types.begin(), types.end());
    std::sort(all.begin(), all.end(), [](const ProgramType* a, const ProgramType* b) {
        return std::tie(a->name(), a->file) < std::tie(b->name(), b->file);
    });
    return all;
}

ProgramTypes::ProgramTypes(const analysis::ReferenceCandidates& candidates, const analysis::WorkspaceTypeGraph* graph,
                           analysis::ImportGraph& imports)
    : candidates_(candidates), graph_(graph), imports_(imports)
{
}

std::vector<analysis::TypeFacts> ProgramTypes::factsOf(const std::string& file) const {
    const Document* doc = candidates_.documentOf(file);
    if (doc && doc->lastParseSucceeded && !doc->ast.empty()) {
        return analysis::TypeGraphExtractor::extract(doc->ast.front().get(), doc->content, doc->tokens, doc->uri);
    }
    const std::string uri = UriUtils::canonicalFileUri(file);
    if (graph_) {
        if (auto facts = graph_->typesIn(uri); !facts.empty()) return facts;
    }
    // Outside of the workspace, or a file without types.
    std::string text;
    if (!utils::readFileText(file, text)) return {};
    if (!analysis::mentions(text, "class") && !analysis::mentions(text, "interface")) return {};
    auto parsed = analysis::WorkspaceFileParser::parse(uri, text);
    return parsed ? std::move(parsed->types) : std::vector<analysis::TypeFacts>{};
}

void ProgramTypes::load(const analysis::ImportGraph::Files& files) {
    for (const auto& file : files) {
        const auto [it, isNew] = byFile_.try_emplace(file);
        if (!isNew) continue;
        for (auto& facts : factsOf(file)) it->second.push_back({file, std::move(facts)});
        // From here on the types stay where they are.
        for (const auto& type : it->second) {
            byName_[type.name()].push_back(&type);
            for (const auto& edge : type.facts.decl.supertypes) bySupertype_[edge.name].push_back(&type);
        }
    }
}

ProgramTypes::Types ProgramTypes::find(const std::string& name, const std::string& file) {
    Types found;
    const auto addThoseIn = [&](const analysis::ImportGraph::Files& files) {
        load(files);
        const auto it = byName_.find(name);
        if (it == byName_.end()) return false;
        for (const auto* type : it->second) {
            if (files.count(type->file)) found.push_back(type);
        }
        return !found.empty();
    };
    if (!addThoseIn({file}) && !addThoseIn(imports_.importsOf(file))) addThoseIn(imports_.programsWith(file));
    return found;
}

ProgramTypes::Types ProgramTypes::supertypes(const ProgramType& type) {
    Types all;
    for (const auto& edge : type.facts.decl.supertypes) {
        const Types meant = find(edge.name, type.file);
        all.insert(all.end(), meant.begin(), meant.end());
    }
    return all;
}

ProgramTypes::Types ProgramTypes::declaring(const ProgramType& type, const std::string& member, TypeMemberKind kind) {
    Types found;
    Types ahead{&type};
    std::unordered_set<const ProgramType*> seen{&type};
    for (std::size_t i = 0; i < ahead.size(); ++i) {
        const ProgramType* current = ahead[i];
        if (current->member(member, kind)) {
            found.push_back(current);
            continue;
        }
        for (const auto* super : supertypes(*current)) {
            if (seen.insert(super).second) ahead.push_back(super);
        }
    }
    return found;
}

ProgramTypes::Types ProgramTypes::below(const ProgramType& type) {
    load(imports_.programsWith(type.file));  // all subtypes are in a program with the type
    Types all{&type};
    std::unordered_set<const ProgramType*> seen{&type};
    for (std::size_t i = 0; i < all.size(); ++i) {
        const auto it = bySupertype_.find(all[i]->name());
        if (it == bySupertype_.end()) continue;
        const Types named = it->second;  // supertypes() can load more
        for (const auto* sub : named) {
            if (seen.count(sub)) continue;
            const Types supers = supertypes(*sub);
            if (std::find(supers.begin(), supers.end(), all[i]) == supers.end()) continue;
            seen.insert(sub);
            all.push_back(sub);
        }
    }
    return all;
}

ProgramTypes::Types ProgramTypes::sharing(const ProgramType& type, const std::string& method) {
    Types all{&type};
    std::unordered_set<const ProgramType*> seen{&type};
    std::unordered_set<const ProgramType*> climbed;
    for (std::size_t i = 0; i < all.size(); ++i) {
        // Every type above one that is below: Base.run is the run of Runner
        // when Both extends Base and implements Runner.
        Types ahead = below(*all[i]);
        for (std::size_t k = 0; k < ahead.size(); ++k) {
            const ProgramType* current = ahead[k];
            if (!climbed.insert(current).second) continue;
            if (current->member(method, TypeMemberKind::Method) && seen.insert(current).second) all.push_back(current);
            const Types supers = supertypes(*current);
            ahead.insert(ahead.end(), supers.begin(), supers.end());
        }
    }
    return all;
}

ProgramTypes::Types ProgramTypes::above(const ProgramType& type) {
    Types all{&type};
    std::unordered_set<const ProgramType*> seen{&type};
    for (std::size_t i = 0; i < all.size(); ++i) {
        const Types supers = supertypes(*all[i]);
        std::copy_if(supers.begin(), supers.end(), std::back_inserter(all),
                     [&seen](const ProgramType* super) { return seen.insert(super).second; });
    }
    return all;
}

ProgramTypes::Types ProgramTypes::named(const std::string& name, const analysis::ImportGraph::Files& files) {
    load(files);
    Types found;
    const Types& all = byName_[name];
    std::copy_if(all.begin(), all.end(), std::back_inserter(found),
                 [&files](const ProgramType* type) { return files.count(type->file) > 0; });
    return found;
}

const ProgramType* ProgramTypes::twinOf(const ProgramType& type) {
    const Types all = named(type.name(), imports_.programsWith(type.file));
    const auto twin = std::find_if(all.begin(), all.end(), [&type](const ProgramType* other) { return other != &type; });
    return twin != all.end() ? *twin : nullptr;
}

bool ProgramTypes::knowsAllAbove(const ProgramType& type) {
    for (const auto* current : above(type)) {
        for (const auto& edge : current->facts.decl.supertypes) {
            if (find(edge.name, current->file).empty() && !analysis::isNativeType(edge.name)) return false;
        }
    }
    return true;
}

ProgramTypes::Types ProgramTypes::withMember(const std::string& file, const std::string& member, TypeMemberKind kind) {
    const auto& files = imports_.programsWith(file);
    load(files);
    Types found;
    for (const auto& path : files) {
        for (const auto& type : byFile_[path]) {
            if (type.member(member, kind)) found.push_back(&type);
        }
    }
    return found;
}

} // namespace mtype::lsp
