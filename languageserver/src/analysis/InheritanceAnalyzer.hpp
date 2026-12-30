#pragma once

#include <vector>

#include "../../../mType/diagnostics/Diagnostic.hpp"

namespace mtype::lsp {

struct Document;

/**
 * What a class or an interface of the document owes the types above it,
 * reported with the compiler's texts and codes: no more than
 * MAX_INHERITANCE_DEPTH levels, an implementation of every inherited abstract
 * method, and a call of the parent's constructor. Unlike the compiler it lists
 * every type that fails. It also warns of overrides without `@Override`.
 *
 * The caller must only run this under the conditions of
 * UnresolvedTypeAnalyzer: the methods of a class that could not be read are
 * not known.
 */
class InheritanceAnalyzer {
public:
    // Never throws; returns nothing if the analysis can't run.
    static std::vector<diagnostics::Diagnostic> analyze(const Document& doc);
};

} // namespace mtype::lsp
