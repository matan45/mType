#pragma once

#include <map>
#include <string>
#include <unordered_map>

namespace mtype::lsp { struct Document; }

namespace mtype::lsp::analysis
{
    // MYT-756 — the types of the receivers of a document's method calls, for a
    // reader of its tokens. All of them are resolved in one walk of the AST:
    // to ask ReceiverTypeResolver about a line reads the whole AST each time.
    class CallReceiverTypes
    {
    public:
        // Borrows the document, which must not be parsed again meanwhile.
        explicit CallReceiverTypes(const Document& doc) : doc_(doc) {}

        // The type of `receiver`, the name before the `.`, in the call
        // `receiver.method(...)` nearest to `line` (0-based): the AST may be
        // that of an earlier text, a few lines off. A receiver without a type
        // there has that of the first `Type name` among the tokens. "" when
        // unknown.
        std::string typeOf(const std::string& receiver, const std::string& method, int line);

    private:
        void readCalls();
        void readTokenPairs();

        const Document& doc_;
        bool isRead_ = false;
        // By "receiver.method", then by line.
        std::unordered_map<std::string, std::map<int, std::string>> calls_;
        std::unordered_map<std::string, std::string> tokenPairs_;
    };
}
