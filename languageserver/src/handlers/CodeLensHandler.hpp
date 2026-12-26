#pragma once

#include <vector>
#include <string>
#include "../utils/LSPTypes.hpp"
#include "../DocumentManager.hpp"

namespace mtype::lsp {

class CodeLensHandler {
public:
    explicit CodeLensHandler(DocumentManager* docMgr);

    std::vector<CodeLens> handleCodeLens(const std::string& uri);

private:
    DocumentManager* documentManager_;
};

} // namespace mtype::lsp
