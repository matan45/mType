#pragma once

#include <vector>

#include "../../../mType/diagnostics/Diagnostic.hpp"

namespace mtype::lsp {

struct Document;

/**
 * MYT-731 — a type argument that does not satisfy its bound, or a wrong number
 * of type arguments (MYT-740), reported with the compiler's own pass
 * (TypeUseBoundsPass), text and code (MT-E2007).
 * Unlike the compiler it lists every violation in the document, and none in
 * the files it imports.
 *
 * The caller must only run this under the conditions of
 * UnresolvedTypeAnalyzer: a class that could not be read has no known bounds
 * or parents.
 */
class BoundAnalyzer {
public:
    // Never throws; returns nothing if the analysis can't run.
    static std::vector<diagnostics::Diagnostic> analyze(const Document& doc);
};

} // namespace mtype::lsp
