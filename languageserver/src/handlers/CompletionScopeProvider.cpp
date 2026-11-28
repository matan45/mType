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

    CompletionEnvironmentRef CompletionScopeProvider::environmentAt(const std::string& uri, const Position& position)
    {
        const Document* doc = documentManager_ ? documentManager_->getDocument(uri) : nullptr;
        if (!doc) return {};
        if (doc->lastParseSucceeded) return {doc->environment, 0, nullptr};
        if (auto context = contextAt(uri, position)) {
            if (context->overlayId == 0) return {context->environment, 0, nullptr};
            return {context->environment, context->overlayId, context};
        }
        return currentTextEnvironment(uri, position.line);
    }

    CompletionEnvironmentRef CompletionScopeProvider::currentTextEnvironment(const std::string& uri, int line)
    {
        dropClosedDocuments();
        const Document* doc = documentManager_ ? documentManager_->getDocument(uri) : nullptr;
        if (!doc) return {};
        if (doc->lastParseSucceeded || !doc->environment) return {doc->environment, 0, nullptr};

        auto it = environmentSlots_.find(uri);
        if (it == environmentSlots_.end() || it->second.parseGeneration != doc->parseGeneration
            || it->second.line != line) {
            it = environmentSlots_.insert_or_assign(
                uri, EnvironmentSlot{doc->parseGeneration, line, buildCurrentTextContext(*doc, line)}).first;
        }
        const auto& context = it->second.context;
        if (!context) return {doc->environment, 0, nullptr};
        return {context->environment, context->overlayId, context};
    }

    std::shared_ptr<const CompletionContext> CompletionScopeProvider::overlayContext(
        const std::string& uri, std::uint64_t overlayId) const
    {
        if (overlayId == 0) return nullptr;
        if (auto it = slots_.find(uri); it != slots_.end() && it->second.context
            && it->second.context->overlayId == overlayId) {
            return it->second.context;
        }
        if (auto it = environmentSlots_.find(uri); it != environmentSlots_.end() && it->second.context
            && it->second.context->overlayId == overlayId) {
            return it->second.context;
        }
        return nullptr;
    }

    std::shared_ptr<const CompletionContext> CompletionScopeProvider::buildCurrentTextContext(
        const Document& doc, int line)
    {
        auto parse = analysis::parseCurrentText(doc.content, line);
        if (!parse) return nullptr;
        auto context = std::make_shared<CompletionContext>();
        context->parse = std::move(*parse);
        auto overlay = analysis::buildCompletionEnvironment(context->parse, doc.uri, *doc.environment);
        if (!overlay) return nullptr;
        context->environment = std::move(overlay);
        context->overlayId = ++overlayCount_;
        return context;
    }

    void CompletionScopeProvider::dropClosedDocuments()
    {
        const auto isOpen = [this](const std::string& uri) {
            return documentManager_ && documentManager_->getDocument(uri) != nullptr;
        };
        for (auto it = slots_.begin(); it != slots_.end();) {
            it = isOpen(it->first) ? std::next(it) : slots_.erase(it);
        }
        for (auto it = environmentSlots_.begin(); it != environmentSlots_.end();) {
            it = isOpen(it->first) ? std::next(it) : environmentSlots_.erase(it);
        }
    }
}
