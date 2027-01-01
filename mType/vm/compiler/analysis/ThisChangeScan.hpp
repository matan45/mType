#pragma once

#include <string>
#include <unordered_set>
#include <vector>
#include "LocalNameScopes.hpp"
#include "../../../ast/ASTNode.hpp"

namespace environment
{
    class Environment;
}

namespace runtimeTypes::klass
{
    class ClassDefinition;
    class MethodDefinition;
}

namespace vm::compiler::analysis
{
    /**
     * The places in a method body of a value class that change `this`, and
     * where the body waits (`await`) before them. In the order the body runs:
     * a store comes after the value it stores, the update of a `for` after the
     * loop's body.
     *
     * `this` changes when a field of it is assigned (`this.x = v`, `x = v`,
     * `x += v`, `x++`), a field of a value object in it (`this.inner.x = v`),
     * or when a method that does this is called on `this` or on such a value
     * object. What is reached through a reference (an object of an ordinary
     * class, an array) is no part of `this`.
     *
     * Only what is certain is named: unlike ValueThisMutation, which says that
     * a method may change `this`, and runs before every class is registered.
     */
    class ThisChangeScan
    {
    public:
        enum class Wait
        {
            None,
            InLoop,  // an `await` in the same loop, later in it
            Before
        };

        struct Change
        {
            std::string name;  // the field of `this`, or the method
            bool isCall;
            Wait wait;
            bool inLambda;
            ast::SourceLocation location;
        };

        // Every class the body uses must be registered.
        ThisChangeScan(const runtimeTypes::klass::ClassDefinition& owner, const environment::Environment& environment);

        std::vector<Change> run(ast::ASTNode* body, const std::vector<std::string>& parameters);

    private:
        using VisitedMethods = std::unordered_set<const runtimeTypes::klass::MethodDefinition*>;

        // A value object inside `this`, or `this`: its class, and the field of
        // `this` it is in ("" for `this`). No class: something else.
        struct Place
        {
            const runtimeTypes::klass::ClassDefinition* type = nullptr;
            std::string field;
        };

        const runtimeTypes::klass::ClassDefinition& owner;
        const environment::Environment& environment;
        LocalNameScopes names;
        std::vector<Change> changes;
        Wait wait = Wait::None;
        bool inLambda = false;
        VisitedMethods* outerVisited = nullptr;

        void scan(ast::ASTNode* node);
        void scanChildren(ast::ASTNode* node);
        void scanLambda(const ast::LambdaNode& lambda);
        // `once` runs before the loop starts and may be null, like the parts.
        void scanLoop(ast::ASTNode* once, const std::vector<ast::ASTNode*>& repeated);
        bool scanLoopNode(ast::ASTNode* node);
        void note(ast::ASTNode* node);
        void noteStore(ast::ASTNode* object, const std::string& member, const ast::ASTNode& site);
        void noteCall(ast::ASTNode* object, const std::string& method, size_t arguments, const ast::ASTNode& site);
        void add(const std::string& name, bool isCall, const ast::ASTNode& site);

        bool isField(const std::string& name) const;
        Place placeOf(ast::ASTNode* object) const;
        bool changesThis(const runtimeTypes::klass::ClassDefinition& type, const std::string& method,
                         size_t arguments) const;
        bool changesThis(const runtimeTypes::klass::ClassDefinition& type,
                         const runtimeTypes::klass::MethodDefinition& method, VisitedMethods& visited) const;
    };
}
