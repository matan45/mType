#include "ProgramLibraries.hpp"
#include <exception>
#include <optional>
#include <utility>
#include "MtcLibSerializer.hpp"
#include "../ProjectNames.hpp"
#include "../../errors/FileException.hpp"

namespace project::mtclib
{
    namespace
    {
        using vm::bytecode::LibraryReference;

        // The names make paths, and they come from a file.
        void requireFileName(const LibraryReference& library)
        {
            if (ProjectNames::problemWithName(library.name).empty() &&
                ProjectNames::problemWithVersion(library.version).empty()) return;
            throw errors::FileException("The program names a library that no file can have: '" + library.name + "' " +
                                        library.version);
        }

        // What the file is, if it is not the library.
        std::string mismatch(const LibraryReference& library, const MtcLibMetadata& found)
        {
            if (found.name != library.name) return "library '" + found.name + "'";
            return found.version == library.version ? std::string() : "version " + found.version;
        }

        [[noreturn]] void reportMissing(const LibraryReference& library, const std::string& others,
                                        const MtcPathResolver& places)
        {
            throw errors::FileException(
                "Library '" + library.name + "' " + library.version + ", which the program was compiled with, " +
                "was not found.\n" + (others.empty() ? "" : "  Found instead:" + others + "\n") +
                "  Searched: " + places.describePlaces(library.name) + "\n  Put " + library.name +
                ".mtcLib into a 'libs' folder beside the program, or build the program again.");
        }

        MtcLibProgram findOne(const LibraryReference& library, const MtcPathResolver& places)
        {
            requireFileName(library);
            std::optional<MtcLibProgram> sameVersion;
            std::string others;
            for (const auto& path : places.candidates(library.name, library.version))
            {
                try
                {
                    MtcLibProgram found = MtcLibSerializer::readFile(path);
                    const std::string other = mismatch(library, found.metadata);
                    if (!other.empty()) others += "\n    " + path + ": " + other;
                    else if (found.metadata.sourceHash == library.sourceHash) return found;
                    else if (!sameVersion) sameVersion = std::move(found);
                }
                catch (const std::exception& e)
                {
                    others += std::string("\n    ") + e.what();  // damaged: another place may have it
                }
            }
            if (!sameVersion) reportMissing(library, others, places);
            return std::move(*sameVersion);
        }
    }

    std::vector<MtcLibProgram> ProgramLibraries::find(const std::vector<LibraryReference>& needed,
                                                      const MtcPathResolver& places, std::vector<std::string>& notes)
    {
        std::vector<MtcLibProgram> libraries;
        for (const auto& library : needed)
        {
            libraries.push_back(findOne(library, places));
            std::string note = changedSince(library, libraries.back(), "the program");
            if (!note.empty()) notes.push_back(std::move(note));
        }
        return libraries;
    }

    std::string ProgramLibraries::changedSince(const LibraryReference& compiledWith, const MtcLibProgram& found,
                                               const std::string& user)
    {
        const auto& metadata = found.metadata;
        if (metadata.version != compiledWith.version || metadata.sourceHash == compiledWith.sourceHash) return {};
        return "library '" + compiledWith.name + "' (" + found.path + ") has changed since " + user +
               " was compiled with it: build " + user + " again";
    }
}
