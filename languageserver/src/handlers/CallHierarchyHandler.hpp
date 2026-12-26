#pragma once

#include "../DocumentManager.hpp"
#include "../analysis/WorkspaceSymbolIndex.hpp"
#include "../protocol/CancellationToken.hpp"
#include "../utils/LSPTypes.hpp"
#include <memory>
#include <string>
#include <vector>

namespace mtype::lsp {

// Call hierarchy support: prepare → incomingCalls / outgoingCalls.
//
// Items are top-level functions, methods of classes and interfaces, and
// constructors with an explicit ConstructorNode. A call belongs to what its
// receiver's type declares (CallResolver.hpp); only where that type is
// unknown, to every class with a method of the name. Lambdas are transparent:
// calls inside their bodies bubble up to the enclosing real callable. A call in
// the initial value of a field has the field as its caller, one in top-level
// code the file (MYT-756).
// Overloads of the same (name, class) collapse into one CallHierarchyItem;
// per-overload precision would require argument-type inference (out of scope).
//
// Callers are searched for in the open documents and in the workspace files
// that have the name in their text; callees are found through the imports of
// the item's file.
class CallHierarchyHandler {
public:
    CallHierarchyHandler(DocumentManager* docMgr,
                         std::shared_ptr<analysis::WorkspaceSymbolIndex> workspaceIndex = nullptr);

    // textDocument/prepareCallHierarchy
    std::vector<CallHierarchyItem> handlePrepare(const std::string& uri,
                                                 const Position& position);

    // callHierarchy/incomingCalls
    std::vector<CallHierarchyIncomingCall> handleIncoming(
        const CallHierarchyItem& item, const CancellationToken& cancellation = CancellationToken::none());

    // callHierarchy/outgoingCalls
    std::vector<CallHierarchyOutgoingCall> handleOutgoing(const CallHierarchyItem& item);

private:
    DocumentManager* documentManager_;
    std::shared_ptr<analysis::WorkspaceSymbolIndex> workspaceIndex_;
};

} // namespace mtype::lsp
