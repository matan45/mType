#include "CallAnalyzer.hpp"

#include "OpenTypeArguments.hpp"
#include "TypedWalk.hpp"
#include "../DocumentManager.hpp"

#include "../../../mType/ast/nodes/classes/ClassNode.hpp"
#include "../../../mType/ast/nodes/classes/ConstructorNode.hpp"
#include "../../../mType/ast/nodes/classes/MethodCallNode.hpp"
#include "../../../mType/ast/nodes/classes/NewNode.hpp"
#include "../../../mType/ast/nodes/classes/SuperConstructorCallNode.hpp"
#include "../../../mType/ast/nodes/classes/ThisConstructorCallNode.hpp"
#include "../../../mType/ast/nodes/functions/FunctionCallNode.hpp"
#include "../../../mType/ast/nodes/statements/BlockNode.hpp"
#include "../../../mType/ast/nodes/statements/ProgramNode.hpp"
#include "../../../mType/environment/Environment.hpp"
#include "../../../mType/optimizer/passes/shared/GeneratedCodePlace.hpp"
#include "../../../mType/types/TypeConversionUtils.hpp"
#include "../../../mType/vm/compiler/overload/AccessibleOverloads.hpp"
#include "../../../mType/vm/compiler/overload/ConstructorRanking.hpp"
#include "../../../mType/vm/compiler/registration/MemberLinkName.hpp"
#include "../../../mType/vm/compiler/types/ConstructorAccess.hpp"
#include "../../../mType/vm/compiler/types/SupertypeProjector.hpp"
#include "../../../mType/vm/compiler/types/ThisCallChain.hpp"

#include <algorithm>
#include <memory>
#include <string>

namespace mtype::lsp {

namespace {

namespace classes = ast::nodes::classes;
using runtimeTypes::klass::ClassDefinition;
using vm::compiler::overload::AccessibleOverloads;
using vm::compiler::overload::ConstructorRanking;
using vm::compiler::registration::MemberLinkName;
using vm::compiler::types::ConstructorAccess;
using Constructor = ConstructorRanking::Constructor;
using Arguments = std::vector<std::unique_ptr<ast::ASTNode>>;

// `Crate<T>` in `class Crate<T extends Int>`.
std::string ownType(const classes::ClassNode& cls) {
    std::string arguments;
    for (const auto& parameter : cls.getGenericParameters()) {
        arguments += (arguments.empty() ? "" : ",") + parameter.name;
    }
    return arguments.empty() ? cls.getClassName() : cls.getClassName() + "<" + arguments + ">";
}

class CallWalk final : public analysis::TypedWalk {
public:
    explicit CallWalk(const Document& doc)
        : TypedWalk(doc), environment_(*doc.environment), openTypeArguments_(environment_, hierarchy()) {}

private:
    const environment::Environment& environment_;
    const analysis::OpenTypeArguments openTypeArguments_;
    vm::compiler::types::ThisCallChain thisCalls_;

    void judge(const ast::ASTNode* node) override {
        if (auto* creation = dynamic_cast<const classes::NewNode*>(node)) {
            check(node, [&] { checkNew(*creation); });
        } else if (auto* call = dynamic_cast<const classes::SuperConstructorCallNode*>(node)) {
            check(node, [&] { checkSuper(*call); });
        } else if (auto* call = dynamic_cast<const classes::ThisConstructorCallNode*>(node)) {
            check(node, [&] { checkThis(*call); });
        } else if (auto* call = dynamic_cast<const ast::nodes::functions::FunctionCallNode*>(node)) {
            if (openTypeArguments_.isCandidate(*call)) check(node, [&] { openTypeArguments_.check(*call, place()); });
        } else if (auto* call = dynamic_cast<const classes::MethodCallNode*>(node)) {
            if (openTypeArguments_.isCandidate(*call)) check(node, [&] { openTypeArguments_.check(*call, place()); });
        }
    }

    analysis::OpenTypeArguments::Place place() {
        const ast::ASTNode* parent = path().size() > 1 ? path()[path().size() - 2] : nullptr;
        const bool isStatement = dynamic_cast<const ast::nodes::statements::BlockNode*>(parent) ||
                                 dynamic_cast<const ast::nodes::statements::ProgramNode*>(parent);
        return {typesHere(), scopeHere(), isStatement};
    }

    void checkNew(const classes::NewNode& creation) {
        const std::string& type = creation.getClassName();
        const auto cls = environment_.findClass(types::TypeConversionUtils::extractBaseTypeName(type));
        if (!cls || cls->isAbstract() || onlyPublic(*cls)) return;
        if (const auto* constructor = calledConstructor(*cls, type, creation.getArguments())) {
            const auto* caller = scopeHere().enclosingClass;
            ConstructorAccess::require(environment_, cls->getName(), *constructor,
                                       caller ? caller->getClassName() : "", placeOf(creation, cls->getName()));
        }
    }

    // The builder that @Builder generates has no places of its own here
    // (GeneratedCodePlace): what is wrong in it is reported at the annotation.
    errors::SourceLocation placeOf(const classes::NewNode& creation, const std::string& builtClass) const {
        if (creation.getLocation().isKnown()) return creation.getLocation();
        for (const auto& root : document().ast) {
            const auto* program = dynamic_cast<const ast::nodes::statements::ProgramNode*>(root.get());
            if (!program) continue;
            for (const auto& statement : program->getStatements()) {
                const auto* cls = dynamic_cast<const classes::ClassNode*>(statement.get());
                if (cls && cls->getClassName() == builtClass) {
                    return optimizer::passes::shared::GeneratedCodePlace(true).of(*cls, {"Builder"});
                }
            }
        }
        return creation.getLocation();
    }

    void checkSuper(const classes::SuperConstructorCallNode& call) {
        const auto* caller = scopeHere().enclosingClass;
        if (!caller || !caller->hasParentClass()) return;
        const std::string& type = caller->getParentClassName();
        const auto parent = environment_.findClass(types::TypeConversionUtils::extractBaseTypeName(type));
        if (!parent || onlyPublic(*parent)) return;
        // When all are private InheritanceAnalyzer says so.
        const auto candidates = ConstructorRanking::withParameterCount(*parent, call.getArgumentCount());
        const bool mayCallOne = std::any_of(candidates.begin(), candidates.end(), [](const Constructor* candidate) {
            return candidate->getAccessModifier() != ast::AccessModifier::PRIVATE;
        });
        const auto* constructor = mayCallOne ? calledConstructor(*parent, type, call.getArguments()) : nullptr;
        if (constructor) {
            ConstructorAccess::require(environment_, parent->getName(), *constructor, caller->getClassName(),
                                       call.getLocation());
        }
    }

    void checkThis(const classes::ThisConstructorCallNode& call) {
        const auto& scope = scopeHere();
        const auto* caller = dynamic_cast<const classes::ConstructorNode*>(scope.enclosingCallable);
        const auto cls = scope.enclosingClass ? environment_.findClass(scope.enclosingClass->getClassName()) : nullptr;
        if (!caller || !cls) return;
        const std::string& name = cls->getName();
        if (const auto* called = calledConstructor(*cls, ownType(*scope.enclosingClass), call.getArguments())) {
            thisCalls_.add(MemberLinkName::constructor(caller->getParametersWithTypes(), name),
                           MemberLinkName::constructor(called->getParametersWithTypes(), name), name,
                           call.getLocation());
        }
    }

    static bool onlyPublic(const ClassDefinition& cls) {
        const auto& constructors = cls.getConstructors();
        return std::all_of(constructors.begin(), constructors.end(), [](const auto& constructor) {
            return constructor->getAccessModifier() == ast::AccessModifier::PUBLIC;
        });
    }

    bool isSameHere(const ClassDefinition& cls, const Constructor& constructor) {
        ConstructorRanking::TypeParameterNames typeParameters;
        for (const auto& parameter : cls.getGenericParameters()) typeParameters.insert(parameter.name);
        const auto& parameters = constructor.getParametersWithTypes();
        return std::all_of(parameters.begin(), parameters.end(), [&](const auto& parameter) {
            return typesHere().isSameHere(parameter.second.toString(), typeParameters);
        });
    }

    // The constructor of `cls`, written `type`, that the call runs: the only one
    // with as many parameters, else the one that fits best. nullptr when that
    // is not certain.
    const Constructor* calledConstructor(const ClassDefinition& cls, const std::string& type,
                                         const Arguments& arguments) {
        const auto candidates = ConstructorRanking::withParameterCount(cls, arguments.size());
        if (candidates.size() < 2) return candidates.empty() ? nullptr : candidates.front();
        const auto argumentTypes = typesHere().ofArguments(arguments);
        if (!argumentTypes || !std::all_of(candidates.begin(), candidates.end(), [&](const Constructor* candidate) {
                return isSameHere(cls, *candidate);
            })) {
            return nullptr;
        }

        const auto bindings = vm::compiler::types::SupertypeProjector(environment_)
                                  .ownerBindings(type, cls.getName())
                                  .value_or(ConstructorRanking::Bindings{});
        ConstructorRanking::TypeParameterNames openTypeParameters;
        for (const auto& parameter : cls.getGenericParameters()) {
            if (!bindings.contains(parameter.name)) openTypeParameters.insert(parameter.name);
        }
        // One that may not be called here counts only when no other takes the
        // arguments (MYT-750).
        const auto* caller = scopeHere().enclosingClass;
        const auto accessible = AccessibleOverloads(environment_, caller ? caller->getClassName() : "")
                                    .among(candidates, cls.getName());
        const ConstructorRanking ranking(environment_, bindings, openTypeParameters);
        const auto best = ranking.bestOf(ranking.anyTakes(accessible, *argumentTypes) ? accessible : candidates,
                                         *argumentTypes);
        return best.size() == 1 && best.front().complete ? best.front().constructor : nullptr;
    }
};

} // namespace

std::vector<diagnostics::Diagnostic> CallAnalyzer::analyze(const Document& doc) {
    try {
        if (!doc.environment) return {};
        return CallWalk(doc).run();
    } catch (...) {
        return {}; // an analysis bug must never break parsing
    }
}

} // namespace mtype::lsp
