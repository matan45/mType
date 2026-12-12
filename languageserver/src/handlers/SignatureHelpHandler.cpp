#include "SignatureHelpHandler.hpp"

#include "CompletionScopeProvider.hpp"
#include "../analysis/CallSiteScanner.hpp"

namespace mtype::lsp {

namespace {

std::string documentationOf(const SignatureInfo& sig) {
    std::string doc = "**" + sig.name + "**\n\n";
    if (sig.isStatic) doc += "_Static method_\n\n";
    if (!sig.parameters.empty()) {
        doc += "**Parameters:**\n";
        for (const auto& param : sig.parameters) {
            doc += "- `" + param.name + "`: " + param.type + "\n";
        }
        doc += "\n";
    }
    if (!sig.returnType.empty()) doc += "**Returns:** " + sig.returnType;
    return doc;
}

json signatureJson(const SignatureInfo& sig, int activeParameter) {
    json params = json::array();
    for (std::size_t i = 0; i < sig.parameters.size(); ++i) {
        const auto& param = sig.parameters[i];
        json label = json::array();
        if (i < sig.label.params.size()) {
            label.push_back(sig.label.params[i].first);
            label.push_back(sig.label.params[i].second);
        }
        params.push_back(json{
            // MYT-430: [start, end] offsets into the signature label, so the
            // editor highlights exactly this parameter even when two share text.
            {"label", label.empty() ? json(param.type + " " + param.name) : label},
            {"documentation", "Parameter: " + param.name + " (" + param.type + ")"}
        });
    }
    return json{
        {"label", sig.label.text},
        {"documentation", json{{"kind", "markdown"}, {"value", documentationOf(sig)}}},
        {"parameters", params},
        {"activeParameter", activeParameter}
    };
}

// Can take the argument being typed: a parameter list long enough, or an
// empty one while the argument list is still empty.
bool fits(const SignatureInfo& sig, int activeParameter, bool argumentTyped) {
    const auto arity = static_cast<int>(sig.parameters.size());
    return arity > activeParameter || (arity == 0 && activeParameter == 0 && !argumentTyped);
}

} // namespace

json SignatureHelp::toJson() const {
    json sigArray = json::array();
    for (const auto& sig : signatures) sigArray.push_back(signatureJson(sig, activeParameter));
    return json{
        {"signatures", sigArray},
        {"activeSignature", activeSignature},
        {"activeParameter", activeParameter}
    };
}

SignatureHelpHandler::SignatureHelpHandler(DocumentManager* docMgr)
    : documentManager_(docMgr),
      scopes_(std::make_unique<CompletionScopeProvider>(docMgr))
{
}

SignatureHelpHandler::~SignatureHelpHandler() = default;

std::optional<SignatureHelp> SignatureHelpHandler::handleSignatureHelp(
    const std::string& uri,
    const Position& position,
    const SignatureHelpRequest& request)
{
    auto* doc = documentManager_->getDocument(uri);
    if (!doc) return std::nullopt;

    auto site = analysis::findCallSite(doc->content, position.line, position.character);
    if (!site) return std::nullopt;

    auto signatures = collect(uri, position, *site);
    if (signatures.empty()) return std::nullopt;

    SignatureHelp help;
    help.activeParameter = site->activeParameter;
    help.activeSignature = selectActiveSignature(signatures, site->activeParameter,
                                                 request.isRetrigger ? request.activeLabel : std::nullopt,
                                                 site->argumentTyped);
    help.signatures = std::move(signatures);
    return help;
}

int SignatureHelpHandler::selectActiveSignature(const std::vector<SignatureInfo>& signatures,
                                                int activeParameter,
                                                const std::optional<std::string>& activeLabel,
                                                bool argumentTyped)
{
    if (signatures.empty()) return 0;
    if (activeLabel) {
        for (std::size_t i = 0; i < signatures.size(); ++i) {
            if (signatures[i].label.text == *activeLabel && fits(signatures[i], activeParameter, argumentTyped)) {
                return static_cast<int>(i);
            }
        }
    }
    for (std::size_t i = 0; i < signatures.size(); ++i) {
        if (fits(signatures[i], activeParameter, argumentTyped)) return static_cast<int>(i);
    }
    // More arguments than any overload takes: the longest one is the closest.
    std::size_t longest = 0;
    for (std::size_t i = 1; i < signatures.size(); ++i) {
        if (signatures[i].parameters.size() > signatures[longest].parameters.size()) longest = i;
    }
    return static_cast<int>(longest);
}

} // namespace mtype::lsp
