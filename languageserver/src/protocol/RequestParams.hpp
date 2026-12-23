#pragma once

#include "RpcError.hpp"
#include "../utils/LSPTypes.hpp"

#include <string>
#include <utility>

// Reads request params. A missing or mistyped member is the client's error
// (InvalidParams, MYT-667); the same json exception from inside a handler is
// the server's.
//
// Members are read with `.at()` only: const `operator[]` on a missing key is
// an assertion in nlohmann::json (undefined behaviour in Release builds), which
// no try/catch can recover from.
namespace mtype::lsp::RequestParams {

template <typename Decode>
auto decode(Decode&& read) -> decltype(read())
{
    try
    {
        return std::forward<Decode>(read)();
    }
    catch (const json::exception& e)
    {
        throw RpcError(ErrorCode::InvalidParams, std::string("Invalid params: ") + e.what());
    }
}

template <typename T>
T member(const json& params, const char* key)
{
    return decode([&]() { return params.at(key).get<T>(); });
}

// params.textDocument.uri
std::string documentUri(const json& params);

// params.position and params.range; LSP positions are never negative.
Position position(const json& params);
Range range(const json& params);

} // namespace mtype::lsp::RequestParams
