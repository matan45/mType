#pragma once

#include "LspTestHarness.hpp"

namespace mtype::lsp::test {

class CompletionHandlerTestSuite {
public:
    void registerTests(LspTestHarness& harness);
};

// MYT-533 — type-parameter receivers, strings and comments, resolve from the
// overlay, general completion from the current text
// (CompletionHandlerTestSuite_Myt533.cpp).
void registerMyt533CompletionTests(LspTestHarness& harness);

// MYT-535 — member completion after a lexer error
// (CompletionHandlerTestSuite_Myt535.cpp).
void registerMyt535CompletionTests(LspTestHarness& harness);

// MYT-555 — member completion on reflection values: Class::forName(...),
// obj.getClass(), and the members they lead to (CompletionHandlerTestSuite_Myt555.cpp).
void registerMyt555CompletionTests(LspTestHarness& harness);

// MYT-556 / MYT-557: completion on Library (statics and members), on the
// Class members leading to it, and on Array's statics
// (CompletionHandlerTestSuite_Myt556.cpp).
void registerMyt556CompletionTests(LspTestHarness& harness);

// MYT-718 — members offered for a bare name in a class
// (CompletionHandlerTestSuite_Myt718.cpp).
void registerMyt718CompletionTests(LspTestHarness& harness);
// MYT-724 — completion on a Promise<T> (CompletionHandlerTestSuite_Myt724.cpp).
void registerMyt724CompletionTests(LspTestHarness& harness);
// MYT-744 — the result of an overloaded call (CompletionHandlerTestSuite_Myt744.cpp).
void registerMyt744CompletionTests(LspTestHarness& harness);

} // namespace mtype::lsp::test
