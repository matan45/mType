#include "ThrownValueCheck.hpp"
#include <string>
#include "CompilerContext.hpp"
#include "ConditionalBranches.hpp"
#include "GenericScopeHelper.hpp"
#include "../types/TypeParameterSpelling.hpp"
#include "../../../errors/TypeException.hpp"
#include "../../../types/TypeConversionUtils.hpp"

namespace vm::compiler::visitors
{
    using ::types::TypeConversionUtils;
    using types::TypeInferenceEngine;
    using types::TypeValidator;

    namespace
    {
        const std::string kException = "Exception";

        // A type that is not known here, also another declaration's type
        // parameter that was not replaced, proves nothing.
        bool isUnknown(const CompilerContext& ctx, value::ValueType type, const std::string& className)
        {
            return type == value::ValueType::VOID ||
                (type == value::ValueType::OBJECT &&
                 (className.empty() || (types::TypeParameterSpelling::matches(*ctx.env, className) &&
                                        !isTypeParamInScope(ctx, className))));
        }

        [[noreturn]] void reject(const std::string& thrown, const std::string& note, const ast::SourceLocation& location)
        {
            throw errors::TypeException("Cannot throw " + thrown + note +
                                            ". Only Exception and classes that inherit from it can be thrown.",
                                        location);
        }
    }

    void ThrownValueCheck::require(CompilerContext& ctx, ast::ASTNode* thrown)
    {
        ConditionalBranches::forEach(ctx, thrown, thrown->getLocation(), [&ctx](ast::ASTNode* value, const auto& place) {
            requireException(ctx, value, place);
        });
    }

    void ThrownValueCheck::requireException(CompilerContext& ctx, ast::ASTNode* value,
                                            const ast::SourceLocation& location)
    {
        if (TypeInferenceEngine::isEffectivelyNullLiteral(value))
        {
            reject("null", "", location);
        }
        const value::ValueType type = ctx.typeInference.inferExpressionType(value);
        const std::string className = TypeConversionUtils::stripNullable(ctx.typeInference.inferExpressionClassName(value));
        if (isUnknown(ctx, type, className))
        {
            return;
        }
        if (type != value::ValueType::OBJECT || ctx.typeValidator.classifyObjectAssignment(kException, className) !=
                                                    TypeValidator::ObjectAssignability::Ok)
        {
            reject("a value of type '" + TypeValidator::operandText(type, className) + "'",
                   ctx.typeValidator.typeParameterNote(kException, className), location);
        }
        if (ctx.typeInference.inferExpressionNullable(value))
        {
            throw errors::TypeException("Cannot throw a value that may be null. Add a null check "
                                        "(if (x != null) { ... }) or change its declared type to non-nullable.",
                                        location);
        }
    }
}
