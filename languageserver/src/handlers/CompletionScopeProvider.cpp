#include "CompletionScopeProvider.hpp"

#include "../DocumentManager.hpp"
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
            context->scope = analysis::resolveScope(context->parse.path, doc->environment);
        }
        slots_[uri] = Slot{doc->parseGeneration, position.line, position.character, context};
        return context;
    }

    void CompletionScopeProvider::dropClosedDocuments()
    {
        for (auto it = slots_.begin(); it != slots_.end();) {
            it = documentManager_ && documentManager_->getDocument(it->first) ? std::next(it) : slots_.erase(it);
        }
    }
}
