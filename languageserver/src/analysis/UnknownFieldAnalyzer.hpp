#pragma once

#include <vector>

#include "../../../mType/diagnostics/Diagnostic.hpp"

namespace mtype::lsp {

struct Document;

/**
 * A field that the receiver's type does not have, reported with the
 * compiler's text and code (FieldExistenceCheck). Unlike the compiler it lists
 * every one in the document.
 *
 * It judges only receivers whose type is certain: not those behind a call that
 * could mean several methods, or a conditional expression. Those are the
 * compiler's to report.
 *
 * The caller must only run this under the conditions of
 * UnresolvedTypeAnalyzer: a class that could not be read has no known fields.
 */
class UnknownFieldAnalyzer {
public:
    // Never throws; returns nothing if the analysis can't run.
    static std::vector<diagnostics::Diagnostic> analyze(const Document& doc);
};

} // namespace mtype::lsp
