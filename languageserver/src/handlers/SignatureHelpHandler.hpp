#pragma once

#include <memory>
#include <optional>
#include <string>
#include <vector>
#include "../utils/LSPTypes.hpp"
#include "../DocumentManager.hpp"
#include "../analysis/SignatureLabel.hpp"

namespace mtype::lsp {

namespace analysis { struct CallSite; }
class CompletionScopeProvider;

struct ParameterInfo {
    std::string name;
    std::string type;
};

// One overload as signature help sends it (MYT-429). `label` is the line
// hover shows for the same callable (analysis/SignatureLabel), with each
// parameter's [start, end) sent as the LSP parameter label (MYT-430).
struct SignatureInfo {
    std::string name;                 // the callee, for the documentation heading
    analysis::SignatureLabel label;
    std::vector<ParameterInfo> parameters;
    std::string returnType;           // "" for a constructor
    bool isStatic = false;
};

struct SignatureHelp {
    std::vector<SignatureInfo> signatures;
    int activeSignature = 0;
    int activeParameter = 0;

    json toJson() const;
};

// The request's context (MYT-431). On a retrigger the editor sends back the
// help it is showing; `activeLabel` is the label of the overload the user
// had selected there, kept while it can still take the arguments typed.
struct SignatureHelpRequest {
    bool isRetrigger = false;
    std::optional<std::string> activeLabel;
};

// textDocument/signatureHelp from the semantic model (MYT-429/430): the call
// around the caret comes from the token stream (analysis/CallSiteScanner),
// its overloads from the document's environment, imports included:
// functions (any case, imported ones too), methods through the receiver's
// type hierarchy (inherited, interface-typed and generic receivers),
// constructors for `new X(`, `this(` and `super(`, and the native builtins
// when no user function has the name.
class SignatureHelpHandler {
public:
    explicit SignatureHelpHandler(DocumentManager* docMgr);
    ~SignatureHelpHandler();

    std::optional<SignatureHelp> handleSignatureHelp(
        const std::string& uri,
        const Position& position,
        const SignatureHelpRequest& request = {}
    );

    // MYT-430 — the active overload among `signatures` (sorted by arity): the
    // one named by `activeLabel` while it can still take `activeParameter + 1`
    // arguments, else the first that can, else the one with the most
    // parameters. An overload with no parameters fits only an empty list:
    // no comma, and nothing typed in the first argument (`argumentTyped`).
    static int selectActiveSignature(const std::vector<SignatureInfo>& signatures,
                                     int activeParameter,
                                     const std::optional<std::string>& activeLabel,
                                     bool argumentTyped = false);

private:
    struct Resolution;

    // Every overload the call names, sorted by arity (stable).
    std::vector<SignatureInfo> collect(const std::string& uri, const Position& position,
                                       const analysis::CallSite& site);
    std::vector<SignatureInfo> functionSignatures(const Resolution& at, const analysis::CallSite& site) const;
    std::vector<SignatureInfo> methodSignatures(const Resolution& at, const analysis::CallSite& site) const;
    std::vector<SignatureInfo> constructorSignatures(const Resolution& at, const analysis::CallSite& site) const;
    static std::string enclosingType(const Resolution& at, const std::string& thisOrSuper);
    static std::vector<std::string> receiverTypes(const Resolution& at, const std::string& receiverText);

    DocumentManager* documentManager_;
    std::unique_ptr<CompletionScopeProvider> scopes_;
};

} // namespace mtype::lsp
