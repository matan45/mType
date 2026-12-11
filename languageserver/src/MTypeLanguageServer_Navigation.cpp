#include "MTypeLanguageServer.hpp"

#include <iostream>

// Request bodies for Go to Implementation (MYT-433) and Type Hierarchy
// (MYT-435). Split from MTypeLanguageServer.cpp, which keeps the routing.

namespace mtype::lsp
{
    namespace
    {
        template <typename Item>
        json toJsonArray(const std::vector<Item>& items)
        {
            json result = json::array();
            for (const auto& item : items) result.push_back(item.toJson());
            return result;
        }
    }

    // Always a list: an empty one when there is nothing, or the request is malformed.
    void MTypeLanguageServer::handleImplementation(const json& id, const json& params)
    {
        try {
            std::string uri = params["textDocument"]["uri"];
            Position position = params["position"];
            sendResponse(id, toJsonArray(implementationHandler_->handleImplementation(uri, position)));
        } catch (const std::exception& e) {
            std::cerr << "[mType LSP] implementation failed: " << e.what() << std::endl;
            sendResponse(id, json::array());
        }
    }

    void MTypeLanguageServer::handlePrepareTypeHierarchy(const json& id, const json& params)
    {
        try {
            std::string uri = params["textDocument"]["uri"];
            Position position = params["position"];
            sendResponse(id, toJsonArray(typeHierarchyHandler_->prepare(uri, position)));
        } catch (const std::exception& e) {
            std::cerr << "[mType LSP] prepareTypeHierarchy failed: " << e.what() << std::endl;
            sendResponse(id, json::array());
        }
    }

    // supertypes / subtypes decode the item the client echoes back; a
    // malformed one is the client's error (-32602), as for call hierarchy.
    void MTypeLanguageServer::handleTypeHierarchySupertypes(const json& id, const json& params)
    {
        try {
            const auto item = params.at("item").get<TypeHierarchyItem>();
            sendResponse(id, toJsonArray(typeHierarchyHandler_->supertypes(item)));
        } catch (const json::exception&) {
            sendError(id, -32602, "invalid typeHierarchy/supertypes params");
        } catch (const std::exception& e) {
            std::cerr << "[mType LSP] typeHierarchy/supertypes failed: " << e.what() << std::endl;
            sendResponse(id, json::array());
        }
    }

    void MTypeLanguageServer::handleTypeHierarchySubtypes(const json& id, const json& params)
    {
        try {
            const auto item = params.at("item").get<TypeHierarchyItem>();
            sendResponse(id, toJsonArray(typeHierarchyHandler_->subtypes(item)));
        } catch (const json::exception&) {
            sendError(id, -32602, "invalid typeHierarchy/subtypes params");
        } catch (const std::exception& e) {
            std::cerr << "[mType LSP] typeHierarchy/subtypes failed: " << e.what() << std::endl;
            sendResponse(id, json::array());
        }
    }
}
