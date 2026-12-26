#include "NameAtCursor.hpp"

#include "../analysis/ReferenceCandidates.hpp"
#include "../../../mType/ast/nodes/statements/AssignmentNode.hpp"
#include "../../../mType/ast/nodes/statements/BlockNode.hpp"
#include "../../../mType/ast/nodes/statements/MemberAssignmentNode.hpp"
#include "../../../mType/vm/compiler/visitors/ConstructorAutoBind.hpp"

#include <algorithm>
#include <utility>

namespace mtype::lsp::callhier {

namespace {

using Kind = NameUse::Kind;

bool imports(const Document& doc, const std::string& file) {
    return doc.importSummary.files.count(analysis::canonicalPath(file)) > 0;
}

bool isVariable(const ::ast::ASTNode* node, const std::string& name) {
    const auto* variable = dynamic_cast<const ne::VariableNode*>(node);
    return variable && variable->getName() == name;
}

// `this.name = name;` in the body.
bool storesParameter(const nc::ConstructorNode& constructor, const std::string& name) {
    const auto* body = dynamic_cast<const ns::BlockNode*>(constructor.getBodyPtr());
    if (!body) return false;
    const auto& statements = body->getStatements();
    return std::any_of(statements.begin(), statements.end(), [&name](const auto& statement) {
        const auto* write = dynamic_cast<const ns::MemberAssignmentNode*>(statement.get());
        return write && write->getMemberName() == name && isVariable(write->getObject(), "this")
            && isVariable(write->getValue(), name);
    });
}

// Whether a parameter `name` of the constructor of `type` fills the field of
// that name.
bool fillsField(const TypeNode& type, const nc::ConstructorNode& constructor, const std::string& name) {
    if (storesParameter(constructor, name)) return false;
    const auto bound = vm::compiler::visitors::ConstructorAutoBind::boundFields(*type.cls,
                                                                                constructor.getParametersWithTypes());
    return std::any_of(bound.begin(), bound.end(), [&name](const auto& field) { return field.fieldName == name; });
}

} // namespace

bool declaresScriptVariable(const Document& doc, const std::string& name) {
    const auto* program = getProgram(&doc);
    if (!program) return false;
    const auto& statements = program->getStatements();
    return std::any_of(statements.begin(), statements.end(), [&name](const auto& statement) {
        const auto* variable = dynamic_cast<const ns::AssignmentNode*>(statement.get());
        // Without a type it writes a variable that is declared elsewhere.
        return variable && variable->getVariableName() == name && variable->getVariableType() != value::ValueType::VOID;
    });
}

std::vector<NameUse> usesOfScriptVariable(const Document& doc, const std::string& name, const std::string& file) {
    const bool isDeclaredHere = analysis::canonicalPath(doc.uri) == analysis::canonicalPath(file);
    auto uses = usesOf(doc, name, !isDeclaredHere && imports(doc, file));
    const auto isOther = [isDeclaredHere](const NameUse& use) {
        return use.kind != Kind::Unbound && !(isDeclaredHere && use.isScriptVariable);
    };
    uses.erase(std::remove_if(uses.begin(), uses.end(), isOther), uses.end());
    return uses;
}

std::string classFilledByName(const Document& doc, const NameUse& use, const std::string& name) {
    const auto* constructor = dynamic_cast<const nc::ConstructorNode*>(use.declaration);
    if (!constructor) return "";
    for (const auto& type : collectTypes(&doc)) {
        const auto constructors = collectConstructors(type);
        if (std::find(constructors.begin(), constructors.end(), constructor) == constructors.end()) continue;
        return fillsField(type, *constructor, name) ? type.name() : "";
    }
    return "";
}

std::unordered_set<const ::ast::ASTNode*> constructorsFilling(const Document& doc, const std::string& type,
                                                              const std::string& name) {
    std::unordered_set<const ::ast::ASTNode*> found;
    for (const auto& declared : collectTypes(&doc)) {
        if (declared.name() != type) continue;
        for (const auto* constructor : collectConstructors(declared)) {
            if (fillsField(declared, *constructor, name)) found.insert(constructor);
        }
    }
    return found;
}

namespace {

// The file that declares the script variable `name` among those that `doc`
// imports, "" for none.
std::string importedVariableFile(DocumentManager& documents, const Document& doc, const std::string& name) {
    const auto& files = doc.importSummary.files;
    analysis::ReferenceCandidates candidates(documents, nullptr);
    candidates.addFilesWith(name, {files.begin(), files.end()});
    for (const auto& uri : candidates.uris()) {
        if (uri != doc.uri && imports(doc, uri) && declaresScriptVariable(*documents.getDocument(uri), name)) return uri;
    }
    return "";
}

} // namespace

std::optional<NameAtCursor> nameAtCursor(DocumentManager& documents, const Document& doc, const std::string& name,
                                         const Position& pos) {
    if (!doc.lastParseSucceeded) return std::nullopt;
    NameAtCursor found;
    found.name = name;
    found.uses = usesOf(doc, name);
    const NameUse* use = useAt(doc, found.uses, pos);
    if (!use || use->kind == Kind::BuiltIn) return std::nullopt;
    if (use->isScriptVariable) found.scriptVariableFile = doc.uri;
    const bool isUnbound = use->kind == Kind::Unbound;
    if (isUnbound && doc.symbolLocations.count(name)) return std::nullopt;  // a type or a function
    if (isUnbound || use->isUntyped) {
        found.scriptVariableFile = importedVariableFile(documents, doc, name);
        if (!found.scriptVariableFile.empty()) {
            found.uses = usesOf(doc, name, true);
            use = useAt(doc, found.uses, pos);
        } else if (isUnbound && declaresScriptVariable(doc, name)) {
            found.scriptVariableFile = doc.uri;  // used before its declaration
        }
    }
    found.use = *use;
    return found;
}

} // namespace mtype::lsp::callhier
