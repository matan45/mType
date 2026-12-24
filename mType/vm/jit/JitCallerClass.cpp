#include "JitCallerClass.hpp"
#include "JitContext.hpp"
#include "../bytecode/BytecodeProgram.hpp"
#include "../../environment/Environment.hpp"
#include "../../environment/registry/ClassDefinition.hpp"
#include "../../environment/registry/ClassRegistry.hpp"
#include "../../types/TypeConversionUtils.hpp"

namespace vm::jit
{
    namespace
    {
        std::string_view classPart(std::string_view qualifiedName)
        {
            const size_t separator = qualifiedName.find("::");
            return separator == std::string_view::npos ? std::string_view{} : qualifiedName.substr(0, separator);
        }

        // emitInlineCalleeBody bumps inlinedCallingClassDepth and writes the
        // owner's c-string into inlinedCallingClassNames.
        std::string_view callerOf(const JitContext& ctx)
        {
            if (ctx.inlinedCallingClassDepth == 0)
            {
                return ctx.callingClassName.empty() && !(ctx.callingFunction == bytecode::INVALID_FN_HANDLE)
                    ? classPart(ctx.program->getFrameName(ctx.callingFunction)) : std::string_view(ctx.callingClassName);
            }
            const char* top = ctx.inlinedCallingClassNames[ctx.inlinedCallingClassDepth - 1];
            return top ? std::string_view(top) : std::string_view{};
        }
    }

    std::string JitCallerClass::of(const JitContext& ctx)
    {
        return std::string(callerOf(ctx));
    }

    bool JitCallerClass::is(const JitContext& ctx, std::string_view className)
    {
        return callerOf(ctx) == className;
    }

    std::string JitCallerClass::ofFunction(const std::string& qualifiedName)
    {
        return std::string(classPart(qualifiedName));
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
