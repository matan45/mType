#pragma once

#include <string>
#include <nlohmann/json.hpp>
#include <ostream>

using json = nlohmann::json;

namespace mtype::lsp {

class JsonRpc {
public:
    static std::string createResponse(const json& id, const json& result) {
        json response = {
            {"jsonrpc", "2.0"},
            {"id", id},
            {"result", result}
        };
        return formatMessage(response);
    }

    static std::string createError(const json& id, int code, const std::string& message) {
        json response = {
            {"jsonrpc", "2.0"},
            {"id", id},
            {"error", {
                {"code", code},
                {"message", message}
            }}
        };
        return formatMessage(response);
    }

    static std::string createNotification(const std::string& method, const json& params) {
        json notification = {
            {"jsonrpc", "2.0"},
            {"method", method},
            {"params", params}
        };
        return formatMessage(notification);
    }

    static void writeMessage(std::ostream& out, const std::string& message) {
        out << "Content-Length: " << message.length() << "\r\n\r\n";
        out << message;
        out.flush();
    }

private:
    static std::string formatMessage(const json& j) {
        // Invalid UTF-8 (a path or source text in another encoding) becomes
        // U+FFFD: throwing here would lose the reply.
        return j.dump(-1, ' ', false, json::error_handler_t::replace);
    }
};

} // namespace mtype::lsp
