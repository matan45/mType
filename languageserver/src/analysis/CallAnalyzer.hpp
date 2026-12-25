#pragma once

#include <vector>

#include "../../../mType/diagnostics/Diagnostic.hpp"

namespace mtype::lsp {

struct Document;

/**
 * Calls the compiler refuses, with its text and code: `new` and `super(...)` of
 * a constructor that may not be used there (ConstructorAccess), `this(...)` that
 * comes back to where it started (ThisCallChain), and calls of a generic
 * function or method whose type arguments nothing says (OpenTypeArguments).
 *
 * It judges a call only when it is certain what it runs. The others are the
 * compiler's to report.
 *
 * The caller must only run this under the conditions of
 * UnresolvedTypeAnalyzer: a class that could not be read proves nothing.
 */
class CallAnalyzer {
public:
    // Never throws; returns nothing if the analysis can't run.
    static std::vector<diagnostics::Diagnostic> analyze(const Document& doc);
};

} // namespace mtype::lsp
