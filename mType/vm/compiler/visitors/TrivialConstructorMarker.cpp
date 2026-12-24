#include "TrivialConstructorMarker.hpp"
#include "ConstructorAutoBind.hpp"
#include "../analysis/DefiniteAssignmentAnalyzer.hpp"
#include "../../../ast/nodes/classes/ClassNode.hpp"
#include "../../../ast/nodes/classes/ConstructorNode.hpp"
#include "../../../ast/nodes/classes/FieldNode.hpp"
#include "../../../environment/registry/ClassDefinition.hpp"
#include "../../../environment/registry/ConstructorDefinition.hpp"
#include "../../../types/TypeConversionUtils.hpp"

namespace vm::compiler::visitors
{
    void TrivialConstructorMarker::mark(const ast::ClassNode& classNode, const ClassPtr& classDef)
    {
        if (!classDef || !classAllowsFastPath(classNode, classDef))
        {
            return;
        }

        const auto& ctorNodes = classNode.getConstructors();
        const auto& ctorDefs = classDef->getConstructors();
        // The registered default constructor's bytecode is the implicit
        // super() and the field initializers, both nothing here.
        if (ctorNodes.empty())
        {
            if (ctorDefs.size() == 1 && ctorDefs[0]->getParameterCount() == 0)
            {
                ctorDefs[0]->setTrivialFieldAssignments({}, {});
            }
            return;
        }
        // Order must line up — ClassRegistrar adds each ctor in AST order. If they
        // don't match (e.g., an implicit default ctor snuck in), bail rather than guess.
        if (ctorNodes.size() != ctorDefs.size())
        {
            return;
        }

        for (size_t i = 0; i < ctorNodes.size(); ++i)
        {
            const auto* ctor = dynamic_cast<const ast::nodes::classes::ConstructorNode*>(ctorNodes[i].get());
            auto assignments = ctor ? fastPathAssignments(classNode, *ctor, classDef) : std::nullopt;
            if (!assignments)
            {
                continue;
            }
            std::vector<std::pair<size_t, size_t>> indexed;
            indexed.reserve(assignments->size());
            for (const auto& [fieldName, paramIndex] : *assignments)
            {
                indexed.emplace_back(classDef->getFieldIndex(fieldName), paramIndex);
            }
            ctorDefs[i]->setTrivialFieldAssignments(std::move(*assignments), std::move(indexed));
        }
    }

    bool TrivialConstructorMarker::classAllowsFastPath(const ast::ClassNode& classNode, const ClassPtr& classDef)
    {
        // Instance field initializers run in the constructor's bytecode only
        // (fields register without a value; allocation applies type defaults).
        for (const auto& field : classNode.getFields())
        {
            const auto* fieldNode = dynamic_cast<const ast::FieldNode*>(field.get());
            if (fieldNode && !fieldNode->getIsStatic() && fieldNode->getInitialValue())
            {
                return false;
            }
        }
        if (hasFinalInstanceFields(classDef))
        {
            return false;
        }
        // The implicit super() of a class with `extends` (compileConstructor
        // emits SUPER_CONSTRUCTOR when the parent has a 0-argument constructor).
        return !classNode.hasParentClass() || superConstructorIsEmpty(classDef);
    }

    bool TrivialConstructorMarker::hasFinalInstanceFields(const ClassPtr& classDef)
    {
        // Final instance fields with inline initializers (e.g. `final int CHANNELS
        // = 32`) are set by the constructor's bytecode prologue, in this class or
        // a parent's constructor.
        for (auto current = classDef; current; current = current->getParentClass())
        {
            for (const auto& [fieldName, fieldDef] : current->getInstanceFields())
            {
                if (fieldDef->isFinal())
                {
                    return true;
                }
            }
        }
        return false;
    }

    bool TrivialConstructorMarker::superConstructorIsEmpty(const ClassPtr& classDef)
    {
        // No parent 0-argument constructor: no super() call. Otherwise it must
        // be flagged trivial with no copies (its class passed these rules);
        // unknown (not marked yet, or loaded from .mtc) counts as not empty.
        const auto parent = classDef->getParentClass();
        const auto* parentDefault = parent ? parent->findConstructor(0) : nullptr;
        return !parentDefault || constructorIsEmpty(parentDefault);
    }

    bool TrivialConstructorMarker::constructorIsEmpty(const runtimeTypes::klass::ConstructorDefinition* ctor)
    {
        return ctor && ctor->isTrivialConstructor() && ctor->getTrivialFieldIndexAssignments().empty();
    }

    std::optional<TrivialConstructorMarker::Assignments> TrivialConstructorMarker::fastPathAssignments(
        const ast::ClassNode& classNode,
        const ast::nodes::classes::ConstructorNode& ctor,
        const ClassPtr& classDef)
    {
        if (ctor.hasSuperInitializer())
        {
            return std::nullopt;
        }
        const auto& params = ctor.getParametersWithTypes();
        std::vector<std::string> paramNames;
        paramNames.reserve(params.size());
        for (const auto& param : params)
        {
            paramNames.push_back(param.first);
        }
        auto body = analysis::DefiniteAssignmentAnalyzer::analyzeTrivialCtor(ctor.getBodyPtr(), paramNames);
        if (!body)
        {
            return std::nullopt;
        }

        // Bytecode order: the auto-bound parameters first, then the body, so a
        // body write to the same field wins.
        Assignments assignments;
        for (const auto& bound : ConstructorAutoBind::boundFields(classNode, params))
        {
            assignments.emplace_back(bound.fieldName, bound.parameterIndex);
        }
        assignments.insert(assignments.end(), body->begin(), body->end());

        // Only this class's own instance fields: inherited fields could
        // legitimately live on the slow path.
        const auto& ownInstanceFields = classDef->getInstanceFields();
        for (const auto& [fieldName, paramIndex] : assignments)
        {
            if (!ownInstanceFields.count(fieldName) || classDef->getFieldIndex(fieldName) == SIZE_MAX)
            {
                return std::nullopt;
            }
        }
        if (needsConversion(ctor, classDef, assignments))
        {
            return std::nullopt;
        }
        return assignments;
    }

    bool TrivialConstructorMarker::needsConversion(const ast::nodes::classes::ConstructorNode& ctor,
                                                   const ClassPtr& classDef, const Assignments& assignments)
    {
        // The bytecode converts an argument to the type of the field it is
        // stored in (FieldStoreCheck::emitConversion); the fast path copies it
        // as it is. The field type is read the way that check reads it (the
        // declared name: registry metadata can report OBJECT).
        const auto kindOf = [](value::ValueType type) {
            return type == value::ValueType::ARRAY ? value::ValueType::OBJECT : type;
        };
        const auto& params = ctor.getParametersWithTypes();
        const auto& ownInstanceFields = classDef->getInstanceFields();
        for (const auto& [fieldName, paramIndex] : assignments)
        {
            const auto field = ownInstanceFields.find(fieldName);
            if (field == ownInstanceFields.end() || !field->second->getUnifiedType() || paramIndex >= params.size())
            {
                return true;
            }
            const value::ValueType declared = ::types::TypeConversionUtils::stringToValueType(
                ::types::TypeConversionUtils::stripNullable(field->second->getUnifiedType()->toCanonicalString()));
            if (kindOf(declared) != kindOf(params[paramIndex].second.basicType))
            {
                return true;
            }
        }
        return false;
    }
}
