#pragma once
#include <memory>
#include <vector>
#include "BundleFile.hpp"
#include "mtclib/MtcLibFormat.hpp"
#include "../ast/ASTNode.hpp"
#include "../diagnostics/Diagnostic.hpp"
#include "../environment/Environment.hpp"
#include "../services/ImportManager.hpp"

namespace project
{
    /**
     * The source files of a project and all they import, parsed as one program:
     * what a library or an executable is compiled from.
     */
    struct ParsedProject
    {
        std::shared_ptr<environment::Environment> environment;
        std::unique_ptr<BundleFile> bundle;
        std::unique_ptr<services::ImportManager> imports; // owns the imported files' ASTs
        std::unique_ptr<ast::ASTNode> root;
        std::vector<mtclib::MtcLibProgram> packages;      // the libraries it was linked with
        std::vector<diagnostics::Diagnostic> warnings;
    };
}
