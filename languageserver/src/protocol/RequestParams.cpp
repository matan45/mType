#include "RequestParams.hpp"

namespace mtype::lsp::RequestParams {

namespace
{
    void requireNotNegative(const Position& position)
    {
        if (position.line < 0 || position.character < 0)
        {
            throw RpcError(ErrorCode::InvalidParams, "Invalid params: negative position");
        }
    }
}

std::string documentUri(const json& params)
{
    return decode([&]() { return params.at("textDocument").at("uri").get<std::string>(); });
}

Position position(const json& params)
{
    const Position result = member<Position>(params, "position");
    requireNotNegative(result);
    return result;
}

Range range(const json& params)
{
    const Range result = member<Range>(params, "range");
    requireNotNegative(result.start);
    requireNotNegative(result.end);
    return result;
}

} // namespace mtype::lsp::RequestParams
