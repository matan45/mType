#include "ImplicitReflectionImport.hpp"

#include "ImportManager.hpp"
#include "../ast/nodes/classes/InterfaceNode.hpp"
#include "../ast/nodes/statements/ImportNode.hpp"
#include "../ast/nodes/statements/ProgramNode.hpp"
#include "../ast/utils/ReflectionDeclarations.hpp"
#include "../constants/StdlibContract.hpp"
#include "../environment/Environment.hpp"
#include "../environment/registry/ClassDefinition.hpp"
#include "../errors/TypeException.hpp"
#include "../optimizer/passes/proxy/ProxyPolicy.hpp"
#include "../optimizer/passes/shared/ImportClosure.hpp"
#include "../util/ReflectionLibraryErrors.hpp"
#include "../util/StandardLibraryRoots.hpp"
#include "../vm/compiler/types/GetClassIntrinsic.hpp"

#include <algorithm>
#include <memory>
#include <string>
#include <unordered_set>
#include <utility>
#include <vector>

namespace services
{
    namespace
    {
        using ast::nodes::statements::ImportNode;
        using ast::nodes::statements::ImportType;
        using ast::nodes::statements::ProgramNode;
        using errors::SourceLocation;
        using errors::TypeException;
        using optimizer::passes::proxy::ProxyPolicy;
        using optimizer::passes::shared::collectProgramClosure;
        using Closure = std::vector<ProgramNode*>;

        // The root's own call first: that is the file the user is looking at.
        const SourceLocation* firstGetClassCall(const Closure& closure)
        {
            for (auto it = closure.rbegin(); it != closure.rend(); ++it)
            {
                if (const auto& call = (*it)->getFirstGetClassCall()) return &*call;
            }
            return nullptr;
        }

        ProgramNode* reflectionProgramIn(const Closure& closure)
        {
            const auto it = std::find_if(closure.begin(), closure.end(), [](const ProgramNode* program)
            {
                return ast::utils::declaresReflectionClass(*program);
            });
            return it == closure.end() ? nullptr : *it;
        }

        std::vector<util::DeclaredType> typesOf(const Closure& programs, const Closure& except)
        {
            const std::unordered_set<const ProgramNode*> skipped(except.begin(), except.end());
            std::vector<util::DeclaredType> types;
            for (const ProgramNode* program : programs)
            {
                if (skipped.count(program) > 0) continue;
                auto declared = ast::utils::declaredTypes(*program);
                types.insert(types.end(), declared.begin(), declared.end());
            }
            return types;
        }

        std::string siteOf(const SourceLocation& location)
        {
            return location.getFilename() + ":" + std::to_string(location.getLine());
        }

        // With an import the user wrote, a class of their own that clashes is
        // the usual duplicate-declaration error; only the mix of two library
        // copies needs explaining.
        void rejectClash(const Closure& closure, const ProgramNode* reflection, const SourceLocation& call,
                         bool importWasWritten)
        {
            const Closure library = collectProgramClosure(const_cast<ProgramNode*>(reflection));
            const auto clash = util::findLibraryClash(typesOf(closure, library), typesOf(library, {}));
            if (!clash || (importWasWritten && !clash->twoLibraries)) return;
            const auto& at = clash->program;
            throw TypeException(clash->message(siteOf(call)), SourceLocation(at.file, at.line, at.column));
        }

        // Where `program` imports the file `imported`, directly or not.
        SourceLocation importOf(const ProgramNode& program, const ProgramNode* imported)
        {
            for (const auto& statement : program.getStatements())
            {
                const auto* import = dynamic_cast<const ImportNode*>(statement.get());
                auto* target = import ? dynamic_cast<ProgramNode*>(import->getImportedAST()) : nullptr;
                if (!target) continue;
                const Closure closure = collectProgramClosure(target);
                if (std::find(closure.begin(), closure.end(), imported) != closure.end()) return import->getLocation();
            }
            return program.getLocation();
        }

        // A linked .mtcLib may declare a class with the name of a mirror class.
        // The first definition wins there, so lib/reflect would compile
        // against the wrong one. `user` is what needs lib/reflect, at `at`.
        void rejectLinkedClash(const environment::Environment& environment, const std::string& user,
                               const SourceLocation& at)
        {
            for (const auto& type : constants::stdlib::CLASSES)
            {
                if (std::string(type.libFile).rfind("reflect/", 0) != 0) continue;
                const auto linked = environment.findClass(type.name);
                if (!linked || linked->getOrigin().library.empty()) continue;
                const bool genuine = std::all_of(type.fields.begin(), type.fields.end(), [&linked](const char* field)
                {
                    return linked->hasField(field);
                });
                if (genuine) continue;
                throw TypeException("class '" + std::string(type.name) + "' of library '" + linked->getOrigin().library
                    + "' has the name of a class of the reflection library that " + user + " needs: rename it there", at);
            }
        }

        util::StandardLibrarySearch searchFor(const ImportManager& imports)
        {
            util::StandardLibrarySearch search;
            search.usedFiles = imports.getImportedFiles();
            std::sort(search.usedFiles.begin(), search.usedFiles.end());  // kept in a hash set
            search.searchPaths = imports.searchDirectories();
            search.aliasTargets = imports.aliasDirectories();
            search.projectRoot = imports.getProjectRoot();
            search.locations = util::StandardLibraryLocations::current();
            return search;
        }

        // The class generated for a @Proxyable interface uses reflect/Proxy.mt.
        // It is not imported here, as Class.mt is: only a script that names
        // Proxy and InvocationHandler itself can use a proxy.
        void requireProxyLibrary(const Closure& closure, const ImportManager& imports,
                                 const environment::Environment& environment)
        {
            const auto* iface = ProxyPolicy::firstProxied({closure.begin(), closure.end()});
            if (!iface || environment.findClass(constants::stdlib::reflect::PROXY)) return;
            const auto types = typesOf(closure, {});
            const bool imported = std::any_of(types.begin(), types.end(), [](const util::DeclaredType& type)
            {
                return type.name == constants::stdlib::reflect::INVOCATION_HANDLER;
            });
            if (imported) return;
            const SourceLocation& at = iface->getLocation();
            throw TypeException(util::missingProxyLibrary(searchFor(imports), at.getFilename()).message, at);
        }

        // The import of `library`'s Class.mt, resolved; null when that file is
        // some other Class.
        std::unique_ptr<ImportNode> importFrom(const util::StandardLibraryRoot& library, ImportManager& imports,
                                               const SourceLocation& call)
        {
            imports.trustDirectory(library.directory);
            const auto* program = dynamic_cast<const ProgramNode*>(imports.parseAndCacheAST(library.classFile));
            if (!program || !ast::utils::declaresReflectionClass(*program)) return nullptr;
            auto import = std::make_unique<ImportNode>(library.classFile, ImportType::WILDCARD, call);
            imports.resolveAllImports(import.get());
            return import;
        }
    }

    void ImplicitReflectionImport::apply(ast::ASTNode* root, ImportManager& imports,
                                         const environment::Environment& environment)
    {
        auto* program = dynamic_cast<ProgramNode*>(root);
        if (!program) return;
        const Closure closure = collectProgramClosure(program);
        requireProxyLibrary(closure, imports, environment);
        const ProgramNode* reflection = reflectionProgramIn(closure);
        const SourceLocation* firstCall = firstGetClassCall(closure);
        if (!firstCall)
        {
            // Class::forName, or any other use of a written import.
            if (reflection) rejectLinkedClash(environment, "this import", importOf(*program, reflection));
            return;
        }
        const SourceLocation call = *firstCall;

        rejectLinkedClash(environment, "getClass()", call);
        if (reflection)
        {
            rejectClash(closure, reflection, call, /*importWasWritten=*/true);
            return;
        }
        if (vm::compiler::types::GetClassIntrinsic::reflectionLibraryLoaded(environment)) return;

        const auto search = searchFor(imports);
        for (const auto& library : search.roots())
        {
            auto import = importFrom(library, imports, call);
            if (!import) continue;
            rejectClash(closure, dynamic_cast<const ProgramNode*>(import->getImportedAST()), call,
                        /*importWasWritten=*/false);
            program->prependStatement(std::move(import));
            return;
        }
        throw TypeException(util::missingReflectionLibrary(search, call.getFilename()).message, call);
    }
}
