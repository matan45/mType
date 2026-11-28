#include "CompletionScopeProvider.hpp"

#include "../DocumentManager.hpp"
#include "../analysis/CompletionEnvironment.hpp"
#include "../analysis/ScopeResolver.hpp"

#include <iterator>

namespace mtype::lsp
{
    CompletionScopeProvider::CompletionScopeProvider(DocumentManager* docMgr)
        : documentManager_(docMgr) {}

    std::shared_ptr<const CompletionContext> CompletionScopeProvider::contextAt(
        const std::string& uri, const Position& position)
    {
        dropClosedDocuments();
        const Document* doc = documentManager_ ? documentManager_->getDocument(uri) : nullptr;
        if (!doc) return nullptr;

        auto it = slots_.find(uri);
        if (it != slots_.end() && it->second.parseGeneration == doc->parseGeneration
            && it->second.line == position.line && it->second.character == position.character) {
            return it->second.context;
        }

        std::shared_ptr<CompletionContext> context;
        if (auto parse = analysis::parseForCompletion(doc->content, position.line, position.character)) {
            context = std::make_shared<CompletionContext>();
            context->parse = std::move(*parse);
            attachEnvironment(*context, *doc);
            if (context->parse.path.empty()) {
                context.reset();
            } else {
                context->scope = analysis::resolveScope(context->parse.path, context->environment);
            }
        }
        slots_[uri] = Slot{doc->parseGeneration, position.line, position.character, context};
        return context;
    }

    // MYT-428 — while the current text doesn't parse, the document's
    // environment is the last good parse's (or has no user classes at all),
    // so the context gets its own, built from its parse; any failure keeps
    // the document's. Before resolveScope: the build re-finds the path.
    void CompletionScopeProvider::attachEnvironment(CompletionContext& context, const Document& doc)
    {
        context.environment = doc.environment;
        if (doc.lastParseSucceeded || !doc.environment) return;
        if (auto overlay = analysis::buildCompletionEnvironment(context.parse, doc.uri, *doc.environment)) {
            context.environment = std::move(overlay);
            context.overlayId = ++overlayCount_;
        }
    }

    void CompletionScopeProvider::dropClosedDocuments()
    {
        for (auto it = slots_.begin(); it != slots_.end();) {
            it = documentManager_ && documentManager_->getDocument(it->first) ? std::next(it) : slots_.erase(it);
        }
    }
}
