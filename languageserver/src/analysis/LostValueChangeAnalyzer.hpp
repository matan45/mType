#pragma once

#include <vector>

#include "../../../mType/diagnostics/Diagnostic.hpp"

namespace mtype::lsp {

struct Document;

/**
 * Changes of `this` that an async method of a value class makes after it has
 * waited, reported with the compiler's own check (LostValueChangeCheck), text
 * and code (MT-E2007). Unlike the compiler it lists every one of the document.
 *
 * The caller must only run this under the conditions of
 * UnresolvedTypeAnalyzer: the classes of the fields must be known.
 */
class LostValueChangeAnalyzer {
public:
    // Never throws; returns nothing if the analysis can't run.
    static std::vector<diagnostics::Diagnostic> analyze(const Document& doc);
};

} // namespace mtype::lsp
