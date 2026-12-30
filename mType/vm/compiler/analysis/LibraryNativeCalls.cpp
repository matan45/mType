#include "LibraryNativeCalls.hpp"

#include "../../../ast/utils/AstChildren.hpp"
#include "../../../ast/nodes/classes/ConstructorNode.hpp"
#include "../../../ast/nodes/functions/FunctionCallNode.hpp"
#include "../../../ast/nodes/functions/FunctionNode.hpp"
#include "../../../ast/utils/ImportClosure.hpp"
#include "../../../constants/CallConstants.hpp"
#include "../../../environment/Environment.hpp"
#include "../../../environment/registry/FunctionRegistry.hpp"
#include "../../../environment/registry/NativeRegistry.hpp"
#include "../../../util/StandardLibraryRoots.hpp"
#include <memory>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

namespace vm::compiler::analysis
{
    namespace
    {
        using ast::nodes::functions::FunctionCallNode;
        using ast::nodes::functions::FunctionNode;

        class Walker
        {
        public:
            explicit Walker(const environment::Environment& environment)
                : natives(environment.getNativeRegistry()), functions(environment.getFunctionRegistry())
            {
            }

            std::set<std::string> run(ast::ASTNode* root)
            {
                if (!natives) return {};
                // Functions of linked libraries are registered already.
                for (const std::string& name : functions ? functions->getAllFunctionNames() : std::vector<std::string>{})
                {
                    if (natives->hasNativeFunction(name)) shadowed.insert(name);
                }
                ast::utils::forEachStatementInClosure(root, [this](ast::ASTNode* statement) { declare(statement); });
                for (const std::string& name : libraryFunctions) shadowed.erase(name);
                if (shadowed.empty()) return {};
                ast::utils::forEachStatementInClosure(root, [this](ast::ASTNode* statement) {
                    if (inLibrary(statement)) rename(statement);
                });
                return std::move(reserved);
            }

        private:
            void declare(ast::ASTNode* statement)
            {
                const auto* function = dynamic_cast<const FunctionNode*>(statement);
                if (!function || !natives->hasNativeFunction(function->getName())) return;
                (inLibrary(statement) ? libraryFunctions : shadowed).insert(function->getName());
            }

            void rename(ast::ASTNode* node)
            {
                if (auto* call = dynamic_cast<FunctionCallNode*>(node))
                {
                    const std::string& name = call->getImportedName();
                    if (shadowed.count(name) != 0)
                    {
                        const std::string native = constants::call::BUILTIN_PREFIX + name;
                        reserved.insert(native);
                        call->setImportedName(native);
                    }
                }
                if (const auto* constructor = dynamic_cast<ast::nodes::classes::ConstructorNode*>(node))
                {
                    if (auto* initializer = constructor->getSuperInitializer()) rename(initializer);
                }
                ast::utils::AstChildren::forEach(node, [this](ast::ASTNode* child) { rename(child); });
            }

            bool inLibrary(const ast::ASTNode* statement)
            {
                const std::string& file = statement->getLocation().getFilename();
                const auto known = libraryFiles.find(file);
                if (known != libraryFiles.end()) return known->second;
                return libraryFiles[file] = util::isStandardLibraryFile(file);
            }

            std::shared_ptr<environment::registry::NativeRegistry> natives;
            std::shared_ptr<environment::registry::FunctionRegistry> functions;
            std::unordered_map<std::string, bool> libraryFiles;
            std::unordered_set<std::string> shadowed;          // natives' names the program's functions have
            std::unordered_set<std::string> libraryFunctions;  // and the library's own functions
            std::set<std::string> reserved;
        };
    }

    std::set<std::string> LibraryNativeCalls::keep(ast::ASTNode* root,
                                                   const environment::Environment& environment)
    {
        return Walker(environment).run(root);
    }
}
