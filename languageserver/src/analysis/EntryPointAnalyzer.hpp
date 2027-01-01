#pragma once

#include <vector>

#include "../../../mType/diagnostics/Diagnostic.hpp"

namespace mtype::lsp {

struct Document;

/**
 * An `@EntryPoint` class that is abstract or has no `main` an executable can
 * run, reported at the annotation with the compiler's own check
 * (AnnotationValidator), text and code (MT-E2007).
 *
 * Needs a parsed document only: the class itself says all of it.
 */
class EntryPointAnalyzer {
public:
    // Never throws; returns nothing if the analysis can't run.
    static std::vector<diagnostics::Diagnostic> analyze(const Document& doc);
};

} // namespace mtype::lsp
