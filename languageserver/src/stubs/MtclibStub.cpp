// mtclib stubs for language server - LSP doesn't load .mtcLib programs at runtime,
// so the native registration paths are skipped. Only the symbols actually
// referenced from EnvironmentBuilder.cpp are stubbed.
#include "../../../mType/project/mtclib/TransitiveDependencyLoader.hpp"
#include "../../../mType/project/mtclib/LibraryNatives.hpp"

namespace project::mtclib
{
    // Of the loader that EnvironmentBuilder makes; it is never asked for a file.
    MtcPathResolver::MtcPathResolver() = default;

    void LibraryNatives::registerAll(std::shared_ptr<environment::Environment> env,
                                     std::shared_ptr<TransitiveDependencyLoader> loader) {
        // No-op for LSP
    }

    void LibraryNatives::cleanup() {
        // No-op for LSP
    }

} // namespace project::mtclib
