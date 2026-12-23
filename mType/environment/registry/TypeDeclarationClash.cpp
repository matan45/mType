#include "TypeDeclarationClash.hpp"
#include "ClassDefinition.hpp"
#include "ClassRegistry.hpp"
#include "InterfaceDefinition.hpp"
#include "InterfaceRegistry.hpp"
#include "../Environment.hpp"

namespace environment::registry
{
    namespace
    {
        using Origin = TypeDeclarationClash::Origin;

        std::string fileName(const std::string& path)
        {
            return path.substr(path.rfind('/') + 1);  // the whole path without a '/'
        }

        bool sameDeclaration(const Origin& a, const Origin& b)
        {
            if (a.shape == 0 || b.shape == 0) return true;  // nothing to compare
            if (a.shape != b.shape) return false;
            return a.sourceFile.empty() || b.sourceFile.empty() || fileName(a.sourceFile) == fileName(b.sourceFile);
        }

        std::string describe(const Origin& origin)
        {
            const std::string owner = origin.library.empty() ? "the program" : "library '" + origin.library + "'";
            return origin.sourceFile.empty() ? owner : owner + " (" + origin.sourceFile + ")";
        }

        // Files of one name are most often two versions of one file, such as a
        // standard library class: renaming is no help there.
        std::string remedy(const Origin& program, const Origin& library)
        {
            const std::string file = fileName(program.sourceFile);
            if (file.empty() || file != fileName(library.sourceFile)) return "rename one of them";
            return "build both with the same " + file + ", or rename one of them";
        }

        std::optional<std::string> compare(const std::string& kind, const std::string& name, const Origin& registered,
                                           const Origin& candidate)
        {
            const bool programAndLibrary = registered.library.empty() != candidate.library.empty();
            if (!programAndLibrary || sameDeclaration(registered, candidate)) return std::nullopt;
            const Origin& program = registered.library.empty() ? registered : candidate;
            const Origin& library = registered.library.empty() ? candidate : registered;
            return kind + " '" + name + "' is declared by " + describe(program) + " and by " + describe(library) +
                   ", and the two declarations are not the same. A program and its libraries have one " + kind +
                   " per name: " + remedy(program, library);
        }
    }

    std::optional<std::string> TypeDeclarationClash::ofClass(const Environment& environment, const std::string& name,
                                                             const Origin& candidate)
    {
        const auto registry = environment.getClassRegistry();
        const auto registered = registry ? registry->findClass(name) : nullptr;
        return registered ? compare("class", name, registered->getOrigin(), candidate) : std::nullopt;
    }

    std::optional<std::string> TypeDeclarationClash::ofInterface(const Environment& environment,
                                                                 const std::string& name, const Origin& candidate)
    {
        const auto registry = environment.getInterfaceRegistry();
        const auto registered = registry ? registry->findInterface(name) : nullptr;
        return registered ? compare("interface", name, registered->getOrigin(), candidate) : std::nullopt;
    }
}
