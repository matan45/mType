#include "FieldExistenceCheck.hpp"
#include <vector>
#include "FieldAccessEmitter.hpp"
#include "GenericScopeHelper.hpp"
#include "../types/BoxOperatorPlan.hpp"
#include "../validation/UnknownFieldText.hpp"
#include "../../../environment/registry/InterfaceDefinition.hpp"
#include "../../../errors/FieldNotFoundException.hpp"
#include "../../../errors/TypeException.hpp"
#include "../../../types/TypeConversionUtils.hpp"

namespace vm::compiler::visitors
{
    using ::types::TypeConversionUtils;

    namespace
    {
        // For "did you mean": the fields the class has, own and inherited.
        std::vector<std::string> fieldNames(const runtimeTypes::klass::ClassDefinition& classDef)
        {
            std::vector<std::string> names;
            const auto addFields = [&](const auto& fields) {
                for (const auto& [name, definition] : fields)
                {
                    names.push_back(name);
                }
            };
            addFields(classDef.getInstanceFields());
            addFields(classDef.getStaticFields());
            for (const auto& ancestor : classDef.getInheritanceChain())
            {
                addFields(ancestor->getInstanceFields());
                addFields(ancestor->getStaticFields());
            }
            return names;
        }
    }

    FieldExistenceCheck::FieldExistenceCheck(CompilerContext& context)
        : ctx(context)
    {
    }

    std::string FieldExistenceCheck::receiverClassName(ast::ASTNode* receiver) const
    {
        return TypeConversionUtils::stripNullable(FieldAccessEmitter(ctx).receiverType(receiver));
    }

    void FieldExistenceCheck::instanceField(ast::ASTNode* receiver, const std::string& field,
                                            const errors::SourceLocation& location) const
    {
        const std::string type = receiverClassName(receiver);
        if (type.empty())
        {
            const std::string box = types::boxOfPrimitive(ctx.typeInference.inferExpressionType(receiver));
            const auto boxClass = box.empty() ? nullptr : ctx.env->findClass(box);
            if (boxClass)
            {
                requireField(boxClass, field, location);
            }
            else if (!box.empty())
            {
                throw errors::FieldNotFoundException(field, box, location);
            }
            return;
        }
        if (TypeConversionUtils::hasArraySuffix(type))
        {
            throw errors::FieldNotFoundException(field, type, location, {"length"});
        }
        const std::string name = TypeConversionUtils::extractBaseTypeName(type);
        if (isTypeParamInScope(ctx, name))
        {
            typeParameterField(name, field, location);
        }
        else if (const auto classDef = ctx.env->findClass(name))
        {
            requireField(classDef, field, location);
        }
        else if (ctx.env->findInterface(name))
        {
            throw errors::TypeException(
                validation::UnknownFieldText::onInterface(field, name), location);
        }
    }

    void FieldExistenceCheck::typeParameterField(const std::string& typeParameter, const std::string& field,
                                                 const errors::SourceLocation& location) const
    {
        std::string boundNames;
        for (const auto& bound : typeParamBoundsInScope(ctx, typeParameter))
        {
            const std::string name =
                TypeConversionUtils::extractBaseTypeName(TypeConversionUtils::stripNullable(bound));
            const auto classDef = ctx.env->findClass(name);
            const bool unknown = !classDef && !ctx.env->findInterface(name);
            if (unknown || (classDef && classDef->getFieldOwnerInHierarchy(field, classDef)))
            {
                return;
            }
            boundNames += (boundNames.empty() ? "" : " & ") + bound;
        }
        throw errors::TypeException(
            validation::UnknownFieldText::onTypeParameter(
                field, typeParameter, boundNames.empty() ? "Object" : boundNames), location);
    }

    void FieldExistenceCheck::superField(const std::string& field, const errors::SourceLocation& location) const
    {
        const auto current = ctx.currentClassNode ? ctx.env->findClass(ctx.currentClassNode->getClassName()) : nullptr;
        if (const auto parent = current ? current->getParentClass() : nullptr)
        {
            requireField(parent, field, location);
        }
    }

    void FieldExistenceCheck::staticField(const std::string& qualifiedName, const errors::SourceLocation& location) const
    {
        const size_t scope = qualifiedName.rfind("::");
        if (scope == std::string::npos)
        {
            return;
        }
        const std::string owner = TypeConversionUtils::extractBaseTypeName(qualifiedName.substr(0, scope));
        if (const auto classDef = ctx.env->findClass(owner))
        {
            requireField(classDef, qualifiedName.substr(scope + 2), location);
        }
        else if (!ctx.env->findInterface(owner))
        {
            throw errors::TypeException("Undefined type '" + owner + "'. Did you forget to import it?", location);
        }
    }

    void FieldExistenceCheck::requireField(const ClassPtr& classDef, const std::string& field,
                                           const errors::SourceLocation& location)
    {
        if (!classDef->getFieldOwnerInHierarchy(field, classDef))
        {
            throw errors::FieldNotFoundException(field, classDef->getName(), location, fieldNames(*classDef));
        }
    }
}
