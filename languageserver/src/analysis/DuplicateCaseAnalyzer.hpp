#pragma once

#include <vector>

#include "../../../mType/diagnostics/Diagnostic.hpp"

namespace mtype::lsp {

struct Document;

/**
 * Case labels with one value and a second `default` in a switch or a match,
 * reported with the compiler's own check (DuplicateCaseCheck), text and code
 * (MT-E2007). Unlike the compiler it lists every one of the document.
 *
 * Needs a parsed document only: literals mean the same whatever is imported.
 */
class DuplicateCaseAnalyzer {
public:
    // Never throws; returns nothing if the analysis can't run.
    static std::vector<diagnostics::Diagnostic> analyze(const Document& doc);
};

} // namespace mtype::lsp
