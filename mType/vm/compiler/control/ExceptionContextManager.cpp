#include "ExceptionContextManager.hpp"
#include <utility>
#include "../../../errors/RuntimeException.hpp"

namespace vm::compiler::control
{
    void ExceptionContextManager::enterTry(TryContext context)
    {
        contextStack.push_back(std::move(context));
    }

    ExceptionContextManager::TryContext ExceptionContextManager::exitTry()
    {
        if (contextStack.empty()) {
            throw errors::RuntimeException("Exception context stack underflow");
        }
        TryContext context = std::move(contextStack.back());
        contextStack.pop_back();
        return context;
    }

    ExceptionContextManager::TryContext* ExceptionContextManager::currentFinally()
    {
        return !contextStack.empty() && contextStack.back().finallyEntry ? &contextStack.back() : nullptr;
    }

    ExceptionContextManager::TryContext* ExceptionContextManager::innermostFinallySince(size_t offset)
    {
        for (auto context = contextStack.rbegin(); context != contextStack.rend(); ++context) {
            if (context->beginOffset < offset) {
                return nullptr;  // it is around the target too, as are the rest
            }
            if (context->finallyEntry) {
                return &*context;
            }
        }
        return nullptr;
    }

    uint32_t ExceptionContextManager::getNestingLevel() const
    {
        return contextStack.empty() ? 0 : static_cast<uint32_t>(contextStack.size() - 1);
    }
}
