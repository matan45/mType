#include "CallHierarchyHandler.hpp"
#include "CallHierarchyHandlerInternal.hpp"
#include "../analysis/ReferenceCandidates.hpp"
#include "../analysis/ScopeResolver.hpp"

#include <optional>
#include <unordered_map>
#include <utility>

namespace mtype::lsp {

using namespace callhier;

namespace {

// The items around or behind calls, in the order they were found, each with the
// ranges of its calls.
template <typename Entry>
class CallGroups {
public:
    // `make` runs for the first call of a `key` only.
    template <typename Make>
    void add(const std::string& key, const Range& call, Make make) {
        const auto [it, isNew] = indexOf_.try_emplace(key, groups_.size());
        if (isNew) groups_.push_back({make(), {}});
        groups_[it->second].ranges.push_back(call);
    }

    struct Group {
        Entry entry;
        std::vector<Range> ranges;
    };
    std::vector<Group>& groups() { return groups_; }

private:
    std::vector<Group> groups_;
    std::unordered_map<std::string, std::size_t> indexOf_;
};

// The field whose initial value a call is in, null elsewhere.
const nc::FieldNode* enclosingField(const AstPath& call) {
    return call.size() > 2 ? dynamic_cast<const nc::FieldNode*>(call[2]) : nullptr;
}

// The function, method, constructor or field around a call; in top-level code
// the file.
ItemId callerOf(const Document& doc, const AstPath& call) {
    const auto* callable = enclosingCallable(call);
    const TypeNode type = enclosingType(call);
    const std::string className = type ? type.name() : "";
    if (auto* fn = dynamic_cast<const nf::FunctionNode*>(callable)) {
        return {type ? kKindMethod : kKindFunction, className, fn->getName()};
    }
    if (auto* method = dynamic_cast<const nc::MethodNode*>(callable)) return {kKindMethod, className, method->getName()};
    if (callable) return {kKindConstructor, className, ""};
    if (const auto* field = enclosingField(call)) return {kKindField, className, field->getName()};
    return {kKindFile, "", fileNameOf(doc)};
}

CallHierarchyItem callerItem(const Document& doc, const ItemId& caller, const AstPath& call) {
    if (caller.kind == kKindFile) return itemForFile(doc);
    const TypeNode type = enclosingType(call);
    if (caller.kind == kKindField) return itemForField(doc, type, *enclosingField(call));
    const auto& location = enclosingCallable(call)->getLocation();
    if (caller.kind == kKindFunction) return itemForFunction(doc, caller.name, location);
    if (caller.kind == kKindConstructor) return itemForConstructor(doc, type, location);
    const auto* method = dynamic_cast<const nc::MethodNode*>(enclosingCallable(call));
    return itemForMethod(doc, type, {caller.name, location, method && method->getIsStatic()});
}

// Whether a call that means `target` can run `item`: it is that, or it
// overrides or implements that.
bool canRun(const ResolvedTarget& target, const ItemId& item, const CallResolver& resolver) {
    if (target.kind != item.kind || target.name != item.name) return false;
    if (target.className == item.className) return true;
    const bool isDispatched = target.kind == kKindMethod && !target.isStatic && !target.isExact;
    return isDispatched && resolver.isBelow(item.className, target.className);
}

// The item of what a call means; nullopt when no document of `candidates`
// declares it. `declared` is a resolver over those documents.
std::optional<CallHierarchyItem> itemForTarget(const ResolvedTarget& target, const CallResolver& declared,
                                               const DocumentManager& documents,
                                               const analysis::ReferenceCandidates& candidates) {
    if (target.kind == kKindFunction) {
        for (const auto& uri : candidates.uris()) {
            const Document* doc = documents.getDocument(uri);
            const auto functions = collectFunctionsByName(doc, target.name);
            if (!functions.empty()) return itemForFunction(*doc, target.name, functions.front()->getLocation());
        }
        return std::nullopt;
    }
    const auto type = declared.findType(target.className);
    if (!type.node) return std::nullopt;
    const Document& doc = *documents.getDocument(type.uri);
    if (target.kind == kKindMethod) {
        const auto methods = collectMethodsByName(type.node, target.name);
        if (methods.empty()) return std::nullopt;
        return itemForMethod(doc, type.node, methods.front());
    }
    const auto constructors = collectConstructors(type.node);
    if (constructors.empty()) return std::nullopt;
    return itemForConstructor(doc, type.node, constructors.front()->getLocation());
}

const analysis::WorkspaceTypeGraph* typeGraphOf(const analysis::WorkspaceSymbolIndex* index) {
    return index ? &index->typeGraph() : nullptr;
}

// The file of the top-level `name` that `doc` uses, "" when unknown.
std::string declaringFile(const Document& doc, const std::string& name, const analysis::WorkspaceSymbolIndex* index) {
    const auto it = doc.symbolLocations.find(name);
    if (it != doc.symbolLocations.end()) return it->second.uri;
    // Not imported by `doc` itself, but by a program that imports both files.
    const auto known = index ? index->findByName(name, 1, doc.uri) : std::vector<analysis::WorkspaceSymbol>{};
    return known.empty() ? "" : known.front().fileUri;
}

} // anonymous namespace

std::vector<CallHierarchyOutgoingCall> callhier::calledItems(
    const Document& doc, const std::vector<AstPath>& calls, DocumentManager& documents,
    const analysis::WorkspaceSymbolIndex* index)
{
    analysis::ReferenceCandidates candidates(documents, index);
    const CallResolver resolver(documents, candidates.uris(), typeGraphOf(index));
    CallGroups<ResolvedTarget> called;
    analysis::ScopeResolver scopes(doc.environment);
    for (const auto& call : calls) {
        for (const auto& target : resolver.resolve(doc, call, scopes)) {
            called.add(groupKey(target.kind, target.className, target.name), callNameRange(doc, *call.back()),
                       [&] { return target; });
        }
    }

    for (const auto& target : called.groups()) {
        const std::string& name = target.entry.className.empty() ? target.entry.name : target.entry.className;
        const std::string file = declaringFile(doc, name, index);
        if (!file.empty()) candidates.addFile(file);
    }
    const CallResolver declared(documents, candidates.uris(), typeGraphOf(index));
    std::vector<CallHierarchyOutgoingCall> out;
    for (auto& target : called.groups()) {
        auto item = itemForTarget(target.entry, declared, documents, candidates);
        if (item) out.push_back({std::move(*item), std::move(target.ranges)});
    }
    return out;
}

std::vector<CallHierarchyIncomingCall> CallHierarchyHandler::handleIncoming(
    const CallHierarchyItem& item, const CancellationToken& cancellation)
{
    const ItemId id = extractId(item);
    if (id.kind.empty() || id.kind == kKindField || id.kind == kKindFile) return {};
    const std::string& name = id.kind == kKindConstructor ? id.className : id.name;
    analysis::ReferenceCandidates candidates(*documentManager_, workspaceIndex_.get(), cancellation);
    // Which methods override another one is known when all files are read.
    if (workspaceIndex_) workspaceIndex_->waitUntilReady(cancellation);
    candidates.addFilesWith(name);
    candidates.addFile(item.uri);  // it may be outside of the workspace
    const CallResolver resolver(*documentManager_, candidates.uris(), typeGraphOf(workspaceIndex_.get()));

    CallGroups<CallHierarchyItem> callers;
    for (const auto& uri : candidates.uris()) {
        cancellation.throwIfCancelled();
        const Document* doc = documentManager_->getDocument(uri);
        if (!doc) continue;
        analysis::ScopeResolver scopes(doc->environment);
        forEachCall(*doc, [&](const AstPath& call) {
            if (calledName(call) != name) return;
            const ItemId caller = callerOf(*doc, call);
            for (const auto& target : resolver.resolve(*doc, call, scopes)) {
                if (!canRun(target, id, resolver)) continue;
                // By file too: every program has its own `main`.
                callers.add(uri + "\x1f" + groupKey(caller.kind, caller.className, caller.name),
                            callNameRange(*doc, *call.back()),
                            [&] { return callerItem(*doc, caller, call); });
                return;
            }
        });
    }

    std::vector<CallHierarchyIncomingCall> out;
    for (auto& caller : callers.groups()) out.push_back({std::move(caller.entry), std::move(caller.ranges)});
    return out;
}

std::vector<CallHierarchyOutgoingCall> CallHierarchyHandler::handleOutgoing(
    const CallHierarchyItem& item)
{
    const ItemId id = extractId(item);
    if (id.kind.empty()) return {};
    analysis::ReferenceCandidates candidates(*documentManager_, workspaceIndex_.get());
    const Document* doc = candidates.addFile(item.uri);
    if (!doc) {  // no file, or none any more: another one may declare it
        const CallResolver declared(*documentManager_, candidates.uris(), typeGraphOf(workspaceIndex_.get()));
        const auto known = itemForTarget({id.kind, id.className, id.name}, declared, *documentManager_, candidates);
        doc = known ? documentManager_->getDocument(known->uri) : nullptr;
    }
    if (!doc) return {};

    std::vector<AstPath> calls;  // those of every overload
    forEachCall(*doc, [&](const AstPath& call) {
        const ItemId caller = callerOf(*doc, call);
        if (caller.kind == id.kind && caller.className == id.className && caller.name == id.name) calls.push_back(call);
    });
    return calledItems(*doc, calls, *documentManager_, workspaceIndex_.get());
}

} // namespace mtype::lsp
