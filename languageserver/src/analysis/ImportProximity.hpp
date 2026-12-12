#pragma once

#include <cstddef>
#include <string>
#include <tuple>

namespace mtype::lsp::analysis
{
    // MYT-441 — how near a candidate file is to the file that would import
    // it, for ranking same-named symbols: from the referencing file's
    // directory, fewer `..` steps first, then fewer path segments. A path
    // that can't be related (another drive) ranks last. Compare with `<`.
    struct ImportProximity
    {
        std::size_t upSteps = static_cast<std::size_t>(-1);
        std::size_t segments = static_cast<std::size_t>(-1);

        bool operator<(const ImportProximity& other) const
        {
            return std::tie(upSteps, segments) < std::tie(other.upSteps, other.segments);
        }
        bool operator==(const ImportProximity& other) const
        {
            return upSteps == other.upSteps && segments == other.segments;
        }
        bool operator!=(const ImportProximity& other) const { return !(*this == other); }
    };

    // `candidateFileUri` is a file:// URI; `referencingFilePath` a file path.
    ImportProximity importProximity(const std::string& candidateFileUri, const std::string& referencingFilePath);
}
