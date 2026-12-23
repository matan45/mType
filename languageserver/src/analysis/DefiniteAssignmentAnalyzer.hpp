#pragma once

#include <vector>

#include "../../../mType/diagnostics/Diagnostic.hpp"

namespace mtype::lsp {

struct Document;

/**
 * MYT-735 — a variable of a non-null class type read before it is assigned,
 * reported with the compiler's own pass (DefiniteAssignmentPass), text and
 * code (MT-E2007). Unlike the compiler it lists every such variable of the
 * document, and none of the files it imports.
 *
 * The caller must only run this under the conditions of
 * UnresolvedTypeAnalyzer: an import that could not be read may assign a
 * global variable.
 */
class DefiniteAssignmentAnalyzer {
public:
    // Never throws; returns nothing if the analysis can't run.
    static std::vector<diagnostics::Diagnostic> analyze(const Document& doc);
};

} // namespace mtype::lsp
