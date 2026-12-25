#include "AccessValidator.hpp"
#include "../../../ast/AccessRule.hpp"
#include "../../bytecode/BytecodeProgram.hpp"

namespace vm::runtime::validation
{
    ast::SourceLocation AccessContext::errorLocation() const
    {
        const auto* found = program ? program->getSourceLocation(instruction) : nullptr;
        return found ? ast::SourceLocation(found->filename, found->line, found->column) : location;
    }

    void AccessValidator::validateFieldAccess(
        const std::string& fieldName,
        ast::AccessModifier accessModifier,
        const AccessContext& context
    )
    {
        if (!isAccessAllowed(accessModifier, context))
        {
            std::string callingContext = context.callingClassName.empty() ?
                "global scope" : context.callingClassName;

            throw errors::AccessViolationException(
                fieldName,
                "field",
                accessModifier,
                context.targetClassName,
                callingContext,
                context.errorLocation()
            );
        }
    }

    void AccessValidator::validateMethodAccess(
        const std::string& methodName,
        ast::AccessModifier accessModifier,
        const AccessContext& context
    )
    {
        if (!isAccessAllowed(accessModifier, context))
        {
            std::string callingContext = context.callingClassName.empty() ?
                "global scope" : context.callingClassName;

            throw errors::AccessViolationException(
                methodName,
                "method",
                accessModifier,
                context.targetClassName,
                callingContext,
                context.errorLocation()
            );
        }
    }

    void AccessValidator::validateConstructorAccess(
        const std::string& className,
        ast::AccessModifier accessModifier,
        const AccessContext& context
    )
    {
        if (!isAccessAllowed(accessModifier, context))
        {
            throw errors::AccessViolationException::ofConstructor(className, accessModifier,
                                                                  context.callingClassName, context.errorLocation());
        }
    }

    bool AccessValidator::canAccess(
        ast::AccessModifier accessModifier,
        const AccessContext& context
    )
    {
        return isAccessAllowed(accessModifier, context);
    }

    bool AccessValidator::isAccessAllowed(
        ast::AccessModifier modifier,
        const AccessContext& context
    )
    {
        return ast::isAccessAllowed(modifier, context.isSameClass, context.isSubclass);
    }
}
