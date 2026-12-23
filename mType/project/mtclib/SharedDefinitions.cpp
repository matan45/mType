#include "SharedDefinitions.hpp"
#include "LibrarySymbolProvider.hpp"
#include "../../environment/registry/ClassDefinition.hpp"
#include "../../environment/registry/ClassRegistry.hpp"
#include "../../environment/registry/FunctionRegistry.hpp"
#include "../../environment/registry/InterfaceDefinition.hpp"
#include "../../environment/registry/InterfaceRegistry.hpp"
#include "../../services/LoadedOrigins.hpp"

namespace project::mtclib
{
    namespace
    {
        // The types of `program` that `leaving` has registered become the
        // library `heir`'s ("" for the main program). The declarations are the
        // same: a different one would not have loaded (TypeDeclarationClash).
        void handOverTo(const std::string& heir, const vm::bytecode::BytecodeProgram& program,
                        const std::string& leaving, environment::Environment& environment)
        {
            for (const auto& meta : program.getClasses()) {
                const auto definition = environment.findClass(meta.name);
                if (definition && definition->getOrigin().library == leaving) {
                    definition->setOrigin(services::LoadedOrigins::ofClass(heir, program, meta));
                }
            }
            for (const auto& meta : program.getInterfaces()) {
                const auto definition = environment.findInterface(meta.name);
                if (definition && definition->getOrigin().library == leaving) {
                    definition->setOrigin(services::LoadedOrigins::ofInterface(heir, meta));
                }
            }
        }
    }

    void SharedDefinitions::handOver(const std::string& leaving, const vm::bytecode::BytecodeProgram* mainProgram,
                                     const Libraries& libraries, environment::Environment& environment)
    {
        if (mainProgram) handOverTo(std::string(), *mainProgram, leaving, environment);
        for (const auto& library : libraries) {
            if (!library || library->metadata.name == leaving) continue;
            handOverTo(library->metadata.name, library->bytecodeProgram, leaving, environment);
        }
    }

    void SharedDefinitions::replaceFunctions(const std::string& leaving, const Libraries& libraries,
                                             const std::shared_ptr<environment::Environment>& environment)
    {
        environment->getFunctionRegistry()->removeLibraryFunctions(leaving);
        for (const auto& library : libraries) {
            if (!library || library->metadata.name == leaving) continue;
            LibrarySymbolProvider::registerFunctionStubs(library->bytecodeProgram, environment, {}, {},
                                                         library->metadata.name);
        }
    }
}
