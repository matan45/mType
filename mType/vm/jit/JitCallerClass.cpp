#include "JitCallerClass.hpp"
#include "JitContext.hpp"
#include "../bytecode/BytecodeProgram.hpp"
#include "../../environment/Environment.hpp"
#include "../../environment/registry/ClassDefinition.hpp"
#include "../../environment/registry/ClassRegistry.hpp"
#include "../../types/TypeConversionUtils.hpp"

namespace vm::jit
{
    // emitInlineCalleeBody bumps inlinedCallingClassDepth and writes the
    // owner's c-string into inlinedCallingClassNames.
    std::string JitCallerClass::of(const JitContext& ctx)
    {
        if (ctx.inlinedCallingClassDepth == 0)
        {
            return ctx.callingClassName.empty() && !(ctx.callingFunction == bytecode::INVALID_FN_HANDLE)
                ? ofFunction(ctx.program->getFrameName(ctx.callingFunction)) : ctx.callingClassName;
        }
        const char* top = ctx.inlinedCallingClassNames[ctx.inlinedCallingClassDepth - 1];
        return top ? top : "";
    }

    std::string JitCallerClass::ofFunction(const std::string& qualifiedName)
    {
        const size_t separator = qualifiedName.find("::");
        return separator == std::string::npos ? "" : qualifiedName.substr(0, separator);
    }

    bool JitCallerClass::isSubclassOf(const std::string& className, const std::string& ancestor,
                                      const JitContext& ctx)
    {
        if (className.empty() || !ctx.environment)
        {
            return false;
        }
        auto registry = ctx.environment->getClassRegistry();
        auto current = registry->findClass(className);
        while (current && current->hasParentClass())
        {
            const std::string parent =
                ::types::TypeConversionUtils::extractBaseTypeName(current->getParentClassName());
            if (parent == ancestor)
            {
                return true;
            }
            current = registry->findClass(parent);
        }
        return false;
    }

    errors::SourceLocation JitCallerClass::locationOf(const JitContext& ctx, size_t ip)
    {
        const auto* loc = ctx.program->getSourceLocation(ip);
        return loc ? errors::SourceLocation(loc->filename, loc->line, loc->column) : errors::SourceLocation();
    }
}
