#include "CompletionRequest.hpp"

#include <exception>
#include <ostream>

namespace mtype::lsp
{
    namespace
    {
        void logFailure(std::ostream& log, const char* what)
        {
            log << "[mtype-lsp] textDocument/completion failed: " << what << "\n";
        }
    }

    json completionResponse(const json& params, const CompletionProvider& complete, std::ostream& log)
    {
        try
        {
            const std::string uri = params.at("textDocument").at("uri").get<std::string>();
            const Position position = params.at("position").get<Position>();
            if (position.line < 0 || position.character < 0)
            {
                logFailure(log, "negative position");
                return json::array();
            }

            json items = json::array();
            for (const auto& item : complete(uri, position))
            {
                items.push_back(item.toJson());
            }
            return items;
        }
        catch (const std::exception& e)
        {
            logFailure(log, e.what());
        }
        catch (...)
        {
            logFailure(log, "unknown exception");
        }
        return json::array();
    }
} // namespace mtype::lsp
