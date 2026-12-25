#include "MTypeLanguageServer.hpp"
#include "protocol/RequestParams.hpp"
#include "utils/JsonArray.hpp"

// Request bodies for Go to Implementation (MYT-433), Call Hierarchy (MYT-299)
// and Type Hierarchy (MYT-435). Split from MTypeLanguageServer.cpp, which
// keeps the routing. Each answers a list, empty when there is nothing.

namespace mtype::lsp
{
    using namespace RequestParams;

    json MTypeLanguageServer::handleImplementation(const json& params)
    {
        return toJsonArray(implementationHandler_->handleImplementation(documentUri(params), position(params)));
    }

    json MTypeLanguageServer::handlePrepareCallHierarchy(const json& params)
    {
        return toJsonArray(callHierarchyHandler_->handlePrepare(documentUri(params), position(params)));
    }

    // The calls and the super- / subtypes decode the item the client echoes back.
    json MTypeLanguageServer::handleCallHierarchyIncomingCalls(const json& params)
    {
        return toJsonArray(callHierarchyHandler_->handleIncoming(member<CallHierarchyItem>(params, "item"), cancellation()));
    }

    json MTypeLanguageServer::handleCallHierarchyOutgoingCalls(const json& params)
    {
        return toJsonArray(callHierarchyHandler_->handleOutgoing(member<CallHierarchyItem>(params, "item")));
    }

    json MTypeLanguageServer::handlePrepareTypeHierarchy(const json& params)
    {
        return toJsonArray(typeHierarchyHandler_->prepare(documentUri(params), position(params)));
    }

    json MTypeLanguageServer::handleTypeHierarchySupertypes(const json& params)
    {
        return toJsonArray(typeHierarchyHandler_->supertypes(member<TypeHierarchyItem>(params, "item")));
    }

    json MTypeLanguageServer::handleTypeHierarchySubtypes(const json& params)
    {
        return toJsonArray(typeHierarchyHandler_->subtypes(member<TypeHierarchyItem>(params, "item")));
    }
} // namespace mtype::lsp
