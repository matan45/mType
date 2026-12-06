#include "FunctionCompiler.hpp"
#include <algorithm>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include "../../../errors/TypeException.hpp"
#include "../../../ast/nodes/expressions/LambdaNode.hpp"
#include "../analysis/LambdaCaptureStability.hpp"
#include "../analysis/NestedReferenceCollector.hpp"
#include "../analysis/ValueThisMutation.hpp"

// MYT-612: how a lambda captures each variable (by value for a variable
// declared in a loop around it) and the checks on those captures.
namespace vm::compiler::visitors
{
    // MYT-612: a field store through a value-class variable replaces its value
    // object (write-back), so to the analysis it stores to the variable.
    // MYT-631: so does a call, through the variable, of a method that changes
    // `this`.
    analysis::CaptureStability FunctionCompiler::analyzeLambdaCaptures(
        ast::LambdaNode* node, const std::vector<variables::VariableTracker::LocalVariable>& capturedVars) const
    {
        std::unordered_map<std::string, std::string> valueClassOf;  // variable -> its value class
        for (const auto& captured : capturedVars)
        {
            std::string base = captured.className.substr(0, captured.className.find('<'));
            if (!base.empty() && base.back() == '?') base.pop_back();
            auto classDef = base.empty() ? nullptr : ctx.env->findClass(base);
            if (classDef && classDef->isValueClass())
            {
                valueClassOf[captured.name] = base;
            }
        }
        return analysis::LambdaCaptureStability::analyze(
            ctx.enclosingBodyRoot, node,
            [&valueClassOf](const std::string& name) { return valueClassOf.count(name) > 0; },
            [&valueClassOf, this](const std::string& name, const std::vector<std::string>& fields,
                                  const std::string& method) {
                auto found = valueClassOf.find(name);
                return found != valueClassOf.end() &&
                       analysis::ValueThisMutation::callChangesVariable(found->second, fields, method, *ctx.env);
            });
    }

    void FunctionCompiler::checkLambdaCaptures(
        ast::LambdaNode* node, const std::vector<variables::VariableTracker::LocalVariable>& capturedVars,
        const analysis::CaptureStability& stability) const
    {
        // MYT-612: a variable declared in a loop around the lambda is a new
        // variable on every iteration, captured by value when the lambda is
        // created, so it may not change afterwards (Java: effectively final).
        if (!stability.reassignedNames.empty())
        {
            const std::string name = *std::min_element(stability.reassignedNames.begin(),
                                                       stability.reassignedNames.end());
            throw errors::TypeException(
                "Variable '" + name + "' is declared in a loop around the lambda and assigned after the "
                "lambda captures it. Each iteration has its own '" + name + "', captured when the lambda "
                "is created: assign it only before the lambda, or copy the value to a new local.",
                node->getLocation());
        }

        // MYT-215: a lambda created inside a loop cannot capture a variable
        // declared outside it whose slot the loop reassigns (the for-loop
        // counter is the canonical case): every lambda would see the last
        // value. Only the names the lambda body references are captured
        // (MYT-613). A variable declared inside the loop is captured by value
        // instead (MYT-612).
        if (!ctx.loopManager.isInLoop())
        {
            return;
        }
        for (const auto& captured : capturedVars)
        {
            if (!captured.isMutated || stability.byValueNames.count(captured.name) > 0) continue;
            throw errors::TypeException(
                "Variable '" + captured.name + "' is mutated within the enclosing "
                "loop and cannot be captured by a lambda. Copy it to a new local "
                "first (e.g., `int snap = " + captured.name + ";` and capture `snap`).",
                node->getLocation());
        }
    }

    // Per captured variable (one per name, captureScopeVariables): by value
    // when it is a per-iteration variable (stability.byValueNames).
    std::vector<bool> FunctionCompiler::lambdaCaptureModes(
        const std::vector<variables::VariableTracker::LocalVariable>& capturedVars,
        const analysis::CaptureStability& stability) const
    {
        std::vector<bool> byValue;
        byValue.reserve(capturedVars.size());
        for (const auto& captured : capturedVars)
        {
            byValue.push_back(!stability.allUnstable && stability.byValueNames.count(captured.name) > 0);
        }
        return byValue;
    }
}
