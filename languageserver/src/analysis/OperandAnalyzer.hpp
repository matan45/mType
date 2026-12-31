#pragma once

#include <vector>

#include "../../../mType/diagnostics/Diagnostic.hpp"

namespace mtype::lsp {

struct Document;

/**
 * MYT-756 - operands that an operator or `await` does not take, conditions that
 * are no bool, `a[i]` of something that is no array, and case labels that can
 * never match, with the compiler's text and code (OperatorTable, TypeValidator,
 * OperatorErrorText, ElementAccess). Unlike the compiler it lists every one in
 * the document.
 *
 * It judges only operands whose type is certain (TypeCertainty), and a nullable
 * one only when nothing near it can have checked it (OperandNullness). The
 * others are the compiler's to report.
 *
 * The caller must only run this under the conditions of
 * UnresolvedTypeAnalyzer: a class that could not be read proves nothing.
 */
class OperandAnalyzer {
public:
    // Never throws; returns nothing if the analysis can't run.
    static std::vector<diagnostics::Diagnostic> analyze(const Document& doc);
};

} // namespace mtype::lsp
