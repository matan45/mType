#pragma once

#include <string>
#include <unordered_map>

namespace ast::nodes::classes { class InterfaceNode; }

namespace ast::utils
{
    /**
     * MYT-598: what an interface declaration says, as text: the number of its
     * type parameters, its parents and modifier, and its methods with their
     * types and nullability. A second declaration of a name is accepted when
     * its shape is the first one's. Type parameters are written by position;
     * parameter names and the order of the methods do not count.
     *
     * Shared by the compiler and the language server (which lists its sources),
     * so both call the same declarations duplicates.
     */
    class InterfaceShape
    {
    public:
        using Names = std::unordered_map<std::string, std::string>;

        // `importedNames`: import alias -> the name it stands for, for a parse
        // that kept the aliases as written.
        static std::string of(const nodes::classes::InterfaceNode& interfaceNode, const Names& importedNames = {});

        // `type` without spaces, each name in `names` replaced by its meaning.
        static std::string spelled(const std::string& type, const Names& names);
    };
}
