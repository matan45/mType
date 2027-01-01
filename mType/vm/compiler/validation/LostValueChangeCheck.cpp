#include "LostValueChangeCheck.hpp"

#include <utility>
#include <vector>
#include "../analysis/ThisChangeScan.hpp"
#include "../../../ast/nodes/classes/ClassNode.hpp"
#include "../../../ast/nodes/classes/MethodNode.hpp"
#include "../../../ast/utils/AstChildren.hpp"
#include "../../../environment/Environment.hpp"
#include "../../../environment/registry/ClassDefinition.hpp"
#include "../../../errors/TypeException.hpp"

namespace vm::compiler::validation
{
    namespace
    {
        using analysis::ThisChangeScan;

        std::string messageFor(const ThisChangeScan::Change& change, const std::string& valueClass)
        {
            const std::string what = change.isCall
                                         ? "Cannot call '" + change.name + "', which changes the value object,"
                                         : "Cannot change field '" + change.name + "'";
            const std::string where =
                change.wait == ThisChangeScan::Wait::Before ? " after an 'await'" : " in a loop that has an 'await'";
            return what + where + " in an async method of value class '" + valueClass +
                   "': the caller gets the value object back at the first wait, so the change would be lost. "
                   "Change it before the first 'await', or return the new value.";
        }
    }

    LostValueChangeCheck::LostValueChangeCheck(const environment::Environment& environment, Report report)
        : environment(environment), report(std::move(report))
    {
    }

    void LostValueChangeCheck::checkAll(ast::ASTNode* node)
    {
        if (auto* owner = dynamic_cast<ast::ClassNode*>(node))
        {
            for (const auto& member : owner->getMethods())
            {
                if (auto* method = dynamic_cast<ast::MethodNode*>(member.get()))
                {
                    check(*owner, *method);
                }
            }
        }
        ast::utils::AstChildren::forEach(node, [this](ast::ASTNode* child) { checkAll(child); });
    }

    void LostValueChangeCheck::check(const ast::ClassNode& owner, const ast::MethodNode& method)
    {
        if (!owner.isValueClass() || !method.getIsAsync() || method.getIsStatic())
        {
            return;
        }
        const auto definition = environment.findClass(owner.getClassName());
        if (!definition)
        {
            return;
        }
        std::vector<std::string> parameters;
        for (const auto& parameter : method.getGenericParameters())
        {
            parameters.push_back(parameter.first);
        }
        for (const auto& change : ThisChangeScan(*definition, environment).run(method.getBodyPtr(), parameters))
        {
            if (change.wait != ThisChangeScan::Wait::None)
            {
                report(messageFor(change, owner.getClassName()), change.location);
            }
        }
    }

    void LostValueChangeCheck::requireNone(const ast::ClassNode& owner, const ast::MethodNode& method,
                                           const environment::Environment& environment)
    {
        LostValueChangeCheck check(environment, [](const std::string& message, const ast::SourceLocation& location) {
            throw errors::TypeException(message, location);
        });
        check.check(owner, method);
    }
}
