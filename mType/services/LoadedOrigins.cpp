#include "LoadedOrigins.hpp"
#include "LoadedSourceFiles.hpp"
#include "../vm/bytecode/DeclarationShape.hpp"

namespace services
{
    using vm::bytecode::DeclarationShape;

    LoadedOrigins::DefinitionOrigin LoadedOrigins::ofClass(const std::string& library, const BytecodeProgram& program,
                                                           const BytecodeProgram::ClassMetadata& metadata)
    {
        return DefinitionOrigin{library, LoadedSourceFiles::ofClass(program, metadata), DeclarationShape::of(metadata),
                                metadata.codeFingerprint};
    }

    LoadedOrigins::DefinitionOrigin LoadedOrigins::ofInterface(const std::string& library,
                                                               const BytecodeProgram::InterfaceMetadata& metadata)
    {
        return DefinitionOrigin{library, LoadedSourceFiles::ofInterface(metadata), DeclarationShape::of(metadata)};
    }
}
