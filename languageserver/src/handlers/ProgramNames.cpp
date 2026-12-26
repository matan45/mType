#include "ProgramNames.hpp"

#include "DeclarationNodes.hpp"
#include "NameAtCursor.hpp"
#include "NameMeanings.hpp"
#include "../DocumentManager.hpp"
#include "../analysis/EnvironmentMerge.hpp"
#include "../analysis/NativeNames.hpp"
#include "../analysis/TypeReferenceCollector.hpp"
#include "../analysis/WorkspaceSymbolIndex.hpp"
#include "../../../mType/environment/EnvironmentBuilder.hpp"

#include <algorithm>
#include <iterator>
#include <set>

namespace mtype::lsp {

namespace {

using analysis::canonicalPath;
using Files = ProgramNames::Files;

Files among(const Files& files, const analysis::ImportGraph::Files& wanted) {
    Files found;
    std::copy_if(files.begin(), files.end(), std::back_inserter(found),
                 [&wanted](const std::string& file) { return wanted.count(file) > 0; });
    return found;
}

template <typename Declares>
Files declaring(const std::vector<const Document*>& documents, Declares declares) {
    std::set<std::string> files;
    for (const auto* doc : documents) {
        if (declares(*doc)) files.insert(canonicalPath(doc->uri));
    }
    return {files.begin(), files.end()};
}

bool callsUndeclared(const Document& doc, const std::string& name) {
    const auto meanings = callhier::meaningsOf(doc, name);
    return std::any_of(meanings.begin(), meanings.end(), [](const callhier::NameMeaning& meaning) {
        return meaning.kind == callhier::NameMeaning::Kind::TopLevel;
    });
}

} // namespace

ProgramNames::ProgramNames(DocumentManager& documents, const analysis::WorkspaceSymbolIndex* index,
                           const CancellationToken& cancellation)
    : documents_(documents)
    , index_(index)
    , cancellation_(cancellation)
    , candidates_(documents, index, cancellation)
    , imports_(documents, candidates_, index, cancellation)
    , types_(candidates_, index ? &index->typeGraph() : nullptr, imports_)
{
}

void ProgramNames::loadImportsWith(const std::string& name, const Document& doc) {
    const auto& files = doc.importSummary.files;
    candidates_.addFilesWith(name, {files.begin(), files.end()});
}

void ProgramNames::loadAllWith(const std::string& name) {
    if (index_) index_->waitUntilReady(cancellation_);
    candidates_.addFilesWith(name);
}

void ProgramNames::loadAmong(const analysis::ImportGraph::Files& files, const std::string& name) {
    candidates_.addFilesWith(name, {files.begin(), files.end()});
}

std::vector<const Document*> ProgramNames::documents() const {
    std::vector<const Document*> all;
    for (const auto& uri : candidates_.uris()) all.push_back(documents_.getDocument(uri));
    return all;
}

// Two files of a program may each have an overload of a function, and a call
// can mean the one that its file does not import.
Files ProgramNames::functionFiles(const std::string& name, const std::string& file) {
    return among(declaringFunction(name), imports_.programsWith(file));
}

Files ProgramNames::topLevelFiles(const std::string& name, const std::string& file) {
    std::set<std::string> files;
    for (const auto* type : types_.find(name, file)) files.insert(type->file);
    return files.empty() ? functionFiles(name, file) : Files{files.begin(), files.end()};
}

// A program has one script variable of a name.
Files ProgramNames::variableFiles(const std::string& name, const std::string& file) {
    const Files files = declaring(documents(), [&](const Document& doc) {
        return callhier::declaresScriptVariable(doc, name);
    });
    const Files imported = among(files, imports_.importsOf(file));
    return imported.empty() ? among(files, imports_.programsWith(file)) : imported;
}

analysis::ImportGraph::Files ProgramNames::connectedWith(const Files& declaring, const std::string& name) {
    const auto connected = [&] {
        analysis::ImportGraph::Files all;
        for (const auto& file : declaring) {
            const auto& files = imports_.programsWith(file);
            all.insert(files.begin(), files.end());
        }
        return all;
    };
    const auto byImports = connected();
    for (const auto* doc : documents()) {
        cancellation_.throwIfCancelled();
        const bool isLoose = !byImports.count(canonicalPath(doc->uri)) && analysis::mentions(doc->content, name);
        if (isLoose) joinDeclaring(*doc, name);
    }
    return connected();
}

const std::vector<ProgramNames::EnvironmentPtr>& ProgramNames::environmentsOf(const Document& doc) {
    const std::string file = canonicalPath(doc.uri);
    const auto [it, isNew] = environments_.try_emplace(file);
    if (!isNew) return it->second;
    for (const auto& root : imports_.rootsOf(file)) {
        cancellation_.throwIfCancelled();
        if (root == file && imports_.joinedTo(file).empty()) continue;
        if (auto environment = environmentOf(doc, root)) it->second.push_back(std::move(environment));
    }
    return it->second;
}

ProgramNames::EnvironmentPtr ProgramNames::environmentOf(const Document& doc, const std::string& root) {
    auto environment = environment::EnvironmentBuilder::createDefault();
    const auto addFrom = [&environment](const Document* from) {
        if (from && from->environment) analysis::registerMissing(*from->environment, *environment);
    };
    addFrom(&doc);
    addFrom(candidates_.addFile(root));
    for (const auto& joined : imports_.joinedTo(root)) addFrom(candidates_.addFile(joined));
    return environment;
}

// Asked for every file with the name, and each time about all of them.
const Files& ProgramNames::declaringFunction(const std::string& name) {
    if (functionsRead_ != candidates_.uris().size()) functionsOf_.clear();
    functionsRead_ = candidates_.uris().size();
    const auto [it, isNew] = functionsOf_.try_emplace(name);
    if (isNew) {
        it->second = declaring(documents(), [&](const Document& doc) {
            return !callhier::collectFunctionsByName(&doc, name).empty();
        });
    }
    return it->second;
}

Files ProgramNames::declaringType(const std::string& name) const {
    std::set<std::string> files;
    if (index_) {
        for (const auto& type : index_->typeGraph().findTypes(name)) files.insert(canonicalPath(type.fileUri));
    }
    for (const auto* doc : documents()) {
        const auto it = doc->symbolLocations.find(name);
        if (it != doc->symbolLocations.end()) files.insert(canonicalPath(it->second.uri));
    }
    return {files.begin(), files.end()};
}

void ProgramNames::joinDeclaring(const Document& doc, const std::string& name) {
    const std::string file = canonicalPath(doc.uri);
    const TypeReferences names = TypeReferenceCollector::collect(doc.ast);
    std::set<std::string> joined;
    for (const auto& type : names.referenced) {
        if (names.genericParams.count(type) || doc.symbolLocations.count(type) || analysis::isNativeType(type)) continue;
        const Files files = declaringType(type);
        if (files.size() == 1 && types_.find(type, file).empty()) joined.insert(files.front());
    }
    if (!analysis::isNativeFunction(name)) {
        const Files& files = declaringFunction(name);
        if (files.size() == 1 && functionFiles(name, file).empty() && callsUndeclared(doc, name)) joined.insert(files.front());
    }
    for (const auto& other : joined) imports_.join(file, other);
    if (!joined.empty()) environments_.clear();
}

} // namespace mtype::lsp
