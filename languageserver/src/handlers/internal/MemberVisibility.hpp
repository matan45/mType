#pragma once

#include "../../../../mType/ast/AccessModifier.hpp"

#include <string>
#include <unordered_set>

namespace mtype::lsp::analysis { class TypeHierarchy; }

namespace mtype::lsp::internal
{
    // Who is completing. Mirrors the runtime rule (AccessValidator.cpp):
    // private members are visible only inside their declaring class,
    // protected ones inside that class and its subclasses; top-level code
    // (no enclosing class) sees public members only.
    //
    // Shared by member completion and completionItem/resolve (MYT-496) so the
    // resolved "N overloads" count matches the visible items.
    struct AccessContext
    {
        std::string enclosingClass;
        std::unordered_set<std::string> lineage;  // enclosingClass + ancestors
    };

    AccessContext makeAccessContext(const analysis::TypeHierarchy& hierarchy,
                                    const std::string& enclosingClass);

    bool isAccessible(ast::AccessModifier access, const std::string& owner,
                      const AccessContext& context);
}
