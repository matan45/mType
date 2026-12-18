#include "LoadedSourceFiles.hpp"
#include <algorithm>
#include <cstddef>
#include <vector>
#include "../environment/registry/DefinitionOrigin.hpp"

namespace services
{
    namespace
    {
        using Program = LoadedSourceFiles::Program;
        using runtimeTypes::klass::DefinitionOrigin;

        // How far past a member's start offset to look when its function's
        // extent is not recorded (records written before link names, v19).
        constexpr size_t kUnlinkedWindow = 16;

        std::string firstLocated(const Program& program, size_t start, size_t count)
        {
            const size_t end = std::min(program.getInstructionCount(), start + count);
            for (size_t ip = start; ip < end; ++ip)
            {
                const auto* location = program.getSourceLocation(ip);
                if (location && !location->filename.empty())
                {
                    return DefinitionOrigin::normalizePath(location->filename);
                }
            }
            return std::string();
        }

        std::string ofMember(const Program& program, const std::string& linkName, size_t startOffset)
        {
            if (!linkName.empty())
            {
                if (const auto* function = program.getFunction(linkName))
                {
                    return firstLocated(program, function->startOffset, function->instructionCount);
                }
            }
            return firstLocated(program, startOffset, kUnlinkedWindow);
        }

        std::string ofAnnotations(const std::vector<Program::AnnotationData>& annotations)
        {
            for (const auto& annotation : annotations)
            {
                std::string file = DefinitionOrigin::normalizePath(annotation.location.getFilename());
                if (!file.empty()) return file;
            }
            return std::string();
        }

        std::string ofMethods(const Program& program, const std::vector<Program::MethodMetadata>& methods)
        {
            for (const auto& method : methods)
            {
                if (method.isAbstract) continue;  // no code
                std::string file = ofMember(program, method.linkName, method.startOffset);
                if (!file.empty()) return file;
            }
            return std::string();
        }
    }

    std::string LoadedSourceFiles::ofClass(const Program& program, const Program::ClassMetadata& metadata)
    {
        for (const auto& ctor : metadata.constructors)
        {
            std::string file = ofMember(program, ctor.linkName, ctor.startOffset);
            if (!file.empty()) return file;
        }
        std::string file = ofMethods(program, metadata.instanceMethods);
        if (file.empty()) file = ofMethods(program, metadata.staticMethods);
        return file.empty() ? ofAnnotations(metadata.annotations) : file;
    }

    std::string LoadedSourceFiles::ofInterface(const Program::InterfaceMetadata& metadata)
    {
        return ofAnnotations(metadata.annotations);
    }
}
