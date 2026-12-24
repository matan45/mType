#include "TypeInferenceEngine.hpp"
#include <cstddef>
#include "../../../types/TypeConversionUtils.hpp"
#include "DeclaredParent.hpp"
#include "NullableSpelling.hpp"
#include "../overload/StaticMemberOwner.hpp"
#include "../../../ast/nodes/expressions/IntegerNode.hpp"
#include "../../../ast/nodes/expressions/FloatNode.hpp"
#include "../../../ast/nodes/expressions/StringNode.hpp"
#include "../../../ast/nodes/expressions/BoolNode.hpp"
#include "../../../ast/nodes/expressions/NullNode.hpp"
#include "../../../ast/nodes/expressions/VariableNode.hpp"
#include "../../../ast/nodes/expressions/BinaryExpNode.hpp"
#include "../../../ast/nodes/expressions/UnaryExpNode.hpp"
#include "../../../ast/nodes/expressions/CastExpression.hpp"
#include "../../../ast/nodes/expressions/LambdaNode.hpp"
#include "../../../ast/nodes/expressions/AwaitExpression.hpp"
#include "../../../ast/nodes/expressions/IndexAccessNode.hpp"
#include "../../../ast/nodes/expressions/ArrayLiteralNode.hpp"
#include "../../../ast/nodes/expressions/ArrayCreationNode.hpp"
#include "../../../ast/nodes/expressions/TernaryExpNode.hpp"
#include "../../../ast/nodes/classes/NewNode.hpp"
#include "../../../ast/nodes/classes/MemberAccessNode.hpp"
#include "../../../ast/nodes/classes/MethodCallNode.hpp"
#include "../../../ast/nodes/classes/FieldNode.hpp"
#include "../../../ast/nodes/classes/SuperMemberAccessNode.hpp"
#include "../../../ast/nodes/classes/SuperMethodCallNode.hpp"
#include "../../../ast/nodes/functions/FunctionCallNode.hpp"
#include "../../../token/TokenType.hpp"

namespace vm::compiler::types
{
    TypeInferenceEngine::TypeInferenceEngine(
        const bytecode::BytecodeProgram& program,
        std::shared_ptr<environment::Environment> environment,
        const variables::VariableTracker& variableTracker,
        const variables::GlobalVariableRegistry& globalRegistry
    )
        : program(program)
        , environment(environment)
        , variableTracker(variableTracker)
        , globalRegistry(globalRegistry)
    {
    }

    bool TypeInferenceEngine::isEffectivelyNullLiteral(ast::ASTNode* node)
    {
        while (auto* cast = dynamic_cast<ast::CastExpression*>(node))
        {
            // `(int) null` is not a null: the cast itself fails.
            if (cast->getTargetType() && NullableSpelling::isPrimitive(cast->getTargetType()->toString()))
            {
                return false;
            }
            node = cast->getExpression();
        }
        return dynamic_cast<ast::NullNode*>(node) != nullptr;
    }

    value::ValueType TypeInferenceEngine::inferLiteralType(ast::ASTNode* node) const
    {
        if (dynamic_cast<ast::IntegerNode*>(node)) return value::ValueType::INT;
        if (dynamic_cast<ast::FloatNode*>(node)) return value::ValueType::FLOAT;
        if (dynamic_cast<ast::StringNode*>(node)) return value::ValueType::STRING;
        if (dynamic_cast<ast::BoolNode*>(node)) return value::ValueType::BOOL;
        if (dynamic_cast<ast::NullNode*>(node)) return value::ValueType::OBJECT;
        if (dynamic_cast<ast::NewNode*>(node)) return value::ValueType::OBJECT;
        if (dynamic_cast<ast::LambdaNode*>(node)) return value::ValueType::OBJECT;
        if (dynamic_cast<ast::nodes::expressions::ArrayLiteralNode*>(node)) return value::ValueType::ARRAY;
        // MYT-282: `new T[N]` parses as ArrayCreationNode (distinct from
        // ArrayLiteralNode). Pre-fix this fell through to VOID and method-arg
        // type checks failed with "expects Object but got void".
        if (dynamic_cast<ast::nodes::expressions::ArrayCreationNode*>(node)) return value::ValueType::ARRAY;
        return value::ValueType::VOID;
    }

    std::shared_ptr<runtimeTypes::klass::FieldDefinition>
    TypeInferenceEngine::resolveQualifiedStaticField(const std::string& varName) const
    {
        size_t pos = varName.rfind("::");
        if (pos == std::string::npos || !environment) {
            return nullptr;
        }

        std::string className = varName.substr(0, pos);
        std::string fieldName = varName.substr(pos + 2);

        auto classDef = environment->getClassRegistry()->findClass(className);
        if (!classDef) {
            return nullptr;
        }

        return classDef->getField(fieldName);
    }

    std::shared_ptr<runtimeTypes::klass::FieldDefinition>
    TypeInferenceEngine::resolveBareStaticField(const std::string& name) const
    {
        if (!currentClassNode || !environment) {
            return nullptr;
        }
        const auto owner = overload::StaticMemberOwner::fieldOwner(
            environment->findClass(currentClassNode->getClassName()), name);
        return owner ? owner->getField(name) : nullptr;
    }

    value::ValueType TypeInferenceEngine::normalizeFieldValueType(
        value::ValueType type, const std::string& typeName) const
    {
        if (type == value::ValueType::ARRAY) {
            return value::ValueType::ARRAY;
        }

        if (!typeName.empty() &&
            (::types::TypeConversionUtils::hasArraySuffix(typeName) || typeName.find("Array<") == 0)) {
            return value::ValueType::ARRAY;
        }

        if (type == value::ValueType::OBJECT && environment && !environment->findClass(typeName)) {
            if (typeName == "Int") return value::ValueType::INT;
            if (typeName == "Float") return value::ValueType::FLOAT;
            if (typeName == "Bool") return value::ValueType::BOOL;
            if (typeName == "String") return value::ValueType::STRING;
        }

        return type;
    }

    value::ValueType TypeInferenceEngine::inferVariableType(ast::VariableNode* varNode) const
    {
        std::string varName = varNode->getName();

        // MYT-377: `Class::FIELD` parses into a single VariableNode whose name is
        // the qualified string. Resolve the static field's declared type so typed
        // parameter/assignment positions infer the real type instead of VOID.
        if (varName.find("::") != std::string::npos) {
            if (auto field = resolveQualifiedStaticField(varName)) {
                auto unifiedType = field->getUnifiedType();
                return normalizeFieldValueType(
                    field->getType(),
                    unifiedType ? unifiedType->toString() : "");
            }
            return value::ValueType::VOID;
        }

        const auto& locals = variableTracker.getLocals();
        for (auto it = locals.rbegin(); it != locals.rend(); ++it) {
            if (it->name == varName) {
                if (!it->className.empty() && it->className.back() == ']') {
                    return value::ValueType::ARRAY;
                }
                return it->type;
            }
        }

        if (globalRegistry.exists(varName)) {
            std::string className = globalRegistry.getClassName(varName);
            if (!className.empty() && className.back() == ']') {
                return value::ValueType::ARRAY;
            }
            return globalRegistry.getType(varName);
        }

        if (currentClassNode && inInstanceMethod) {
            for (const auto& field : currentClassNode->getFields()) {
                if (auto* fieldNode = dynamic_cast<ast::FieldNode*>(field.get())) {
                    if (fieldNode->getName() == varName && !fieldNode->getIsStatic()) {
                        auto genericType = fieldNode->getGenericType();
                        return normalizeFieldValueType(
                            fieldNode->getType(),
                            genericType ? genericType->toString() : "");
                    }
                }
            }

            if (environment && currentClassNode->hasParentClass()) {
                auto parentDef = declaredParentClass(*environment, *currentClassNode);  // MYT-498
                while (parentDef) {
                    auto field = parentDef->getField(varName);
                    if (field && !field->isStatic() &&
                        field->getAccessModifier() != ast::AccessModifier::PRIVATE) {
                        auto unifiedType = field->getUnifiedType();
                        return normalizeFieldValueType(
                            field->getType(),
                            unifiedType ? unifiedType->toString() : "");
                    }

                    parentDef = parentDef->getParentClass();
                }
            }
        }

        if (auto field = resolveBareStaticField(varName)) {
            auto unifiedType = field->getUnifiedType();
            return normalizeFieldValueType(field->getType(), unifiedType ? unifiedType->toString() : "");
        }

        return value::ValueType::VOID;
    }

    value::ValueType TypeInferenceEngine::inferUnaryOperationType(ast::UnaryOpNode* unaryOp) const
    {
        auto operandType = inferExpressionType(unaryOp->getOperand());
        auto op = unaryOp->getOperator();

        if (op == token::TokenType::MINUS || op == token::TokenType::PLUS) {
            if (operandType == value::ValueType::INT || operandType == value::ValueType::FLOAT) {
                return operandType;
            }
        }

        if (op == token::TokenType::NOT) {
            return value::ValueType::BOOL;
        }

        // `-boxed` is the number; `boxed++` stays the box that is stored.
        if (operandType == value::ValueType::OBJECT &&
            op != token::TokenType::INCREMENT && op != token::TokenType::DECREMENT) {
            const std::string box = ::types::TypeConversionUtils::stripNullable(
                inferExpressionClassName(unaryOp->getOperand()));
            for (const auto number : {value::ValueType::INT, value::ValueType::FLOAT}) {
                if (::types::TypeConversionUtils::isBoxClassFor(number, box)) return number;
            }
        }

        return operandType;
    }

    value::ValueType TypeInferenceEngine::inferCastType(ast::CastExpression* castExpr) const
    {
        const auto* targetType = castExpr->getTargetType();
        if (targetType) {
            std::string targetTypeName = targetType->toString();
            if (targetTypeName == "int") return value::ValueType::INT;
            if (targetTypeName == "float") return value::ValueType::FLOAT;
            if (targetTypeName == "string") return value::ValueType::STRING;
            if (targetTypeName == "bool") return value::ValueType::BOOL;
            // MYT-741: `return (T[]) o;` did not fit the return type T[].
            if (::types::TypeConversionUtils::hasArraySuffix(targetTypeName) || targetTypeName.starts_with("Array<")) {
                return value::ValueType::ARRAY;
            }
            return value::ValueType::OBJECT;
        }
        return value::ValueType::VOID;
    }

    value::ValueType TypeInferenceEngine::inferMemberAccessType(ast::MemberAccessNode* memberAccess) const
    {
        // MYT-609: `.length` compiles to ARRAY_LENGTH, an int, unless the
        // receiver is a class or interface (MYT-627: then it reads a field
        // named `length`, typed below). Same test as
        // ClassCompiler::compileMemberAccess.
        if (!memberAccess->getIsStaticAccess() && memberAccess->getMemberName() == "length" &&
            staticArrayShape(memberAccess->getObject()) != ArrayShape::NotArray) {
            return value::ValueType::INT;
        }
        std::string className = inferExpressionClassName(memberAccess->getObject());
        if (!className.empty()) {
            // MYT-603: own or inherited field, seen through the receiver
            // (`b.value` on a Bx<Num[]> is an array; it was unknown).
            if (auto fieldType = receiverFieldType(className, memberAccess->getMemberName())) {
                return *fieldType;
            }
            auto classDef = environment->findClass(className);
            if (classDef) {
                std::string memberName = memberAccess->getMemberName();

                auto field = classDef->getField(memberName);
                if (field) {
                    if (field->getType() == value::ValueType::ARRAY) {
                        return value::ValueType::ARRAY;
                    }
                    return field->getType();
                }

                auto method = classDef->getMethod(memberName);
                if (method) {
                    if (method->getReturnType() == value::ValueType::ARRAY) {
                        return value::ValueType::ARRAY;
                    }

                    if (method->getUnifiedReturnType()) {
                        std::string returnTypeName = method->getUnifiedReturnType()->toString();
                        if (!returnTypeName.empty() &&
                            (::types::TypeConversionUtils::hasArraySuffix(returnTypeName) ||
                             returnTypeName.find("Array<") == 0)) {
                            return value::ValueType::ARRAY;
                        }
                    }
                    return method->getReturnType();
                }
            }
        }
        return value::ValueType::VOID;
    }

    value::ValueType TypeInferenceEngine::inferIndexAccessType(ast::nodes::expressions::IndexAccessNode* indexAccess) const
    {
        std::string collectionClassName = inferExpressionClassName(indexAccess->getCollection());

        std::string elementType;

        if (collectionClassName.find("Array<") == 0)
        {
            size_t start = collectionClassName.find('<');
            size_t end = collectionClassName.rfind('>');
            if (start != std::string::npos && end != std::string::npos && end > start)
            {
                elementType = collectionClassName.substr(start + 1, end - start - 1);
            }
        }
        else if (!collectionClassName.empty() && collectionClassName.length() >= 2 &&
                 collectionClassName.substr(collectionClassName.length() - 2) == "[]")
        {
            elementType = collectionClassName.substr(0, collectionClassName.length() - 2);
        }

        if (!elementType.empty())
        {
            // MYT-600: indexing `Num[][]` gives a `Num[]` row, an array.
            if (::types::TypeConversionUtils::hasArraySuffix(elementType)) return value::ValueType::ARRAY;
            if (elementType == "int") return value::ValueType::INT;
            if (elementType == "float") return value::ValueType::FLOAT;
            if (elementType == "string") return value::ValueType::STRING;
            if (elementType == "bool") return value::ValueType::BOOL;
            return value::ValueType::OBJECT;
        }

        return value::ValueType::VOID;
    }

    value::ValueType TypeInferenceEngine::inferTernaryType(
        ast::nodes::expressions::TernaryExpNode* ternary) const
    {
        value::ValueType trueType = inferExpressionType(ternary->getTrueExpression());
        value::ValueType falseType = inferExpressionType(ternary->getFalseExpression());

        if (trueType == falseType) {
            return trueType;
        }
        // MYT-735: `c ? null : new A()` is an `A?`. A primitive has no nullable
        // form, so `c ? null : 1` stays untyped.
        if (trueType == value::ValueType::NULL_TYPE || falseType == value::ValueType::NULL_TYPE) {
            const value::ValueType other = trueType == value::ValueType::NULL_TYPE ? falseType : trueType;
            const bool isReference = other == value::ValueType::OBJECT || other == value::ValueType::ARRAY;
            return isReference ? other : value::ValueType::VOID;
        }
        // MYT-609: numeric promotion, as in Java and C#: `c ? 1 : 2.5` is a
        // float, its int branch widened (ExpressionCompiler::compileTernaryOp).
        if ((trueType == value::ValueType::INT && falseType == value::ValueType::FLOAT) ||
            (trueType == value::ValueType::FLOAT && falseType == value::ValueType::INT)) {
            return value::ValueType::FLOAT;
        }

        return value::ValueType::VOID;
    }

    value::ValueType TypeInferenceEngine::inferExpressionType(ast::ASTNode* node) const
    {
        if (!node) return value::ValueType::VOID;

        value::ValueType literalType = inferLiteralType(node);
        if (literalType != value::ValueType::VOID) {
            return literalType;
        }

        if (auto* varNode = dynamic_cast<ast::VariableNode*>(node)) {
            return inferVariableType(varNode);
        }

        // Each operation once per outermost inference: finding the overload of
        // a call asks for its arguments' types once per candidate.
        InferenceScope scope(*this);
        if (auto known = typeMemo.find(node); known != typeMemo.end()) {
            return known->second;
        }
        const value::ValueType inferred = inferOperationType(node);
        typeMemo.emplace(node, inferred);
        return inferred;
    }

    value::ValueType TypeInferenceEngine::inferOperationType(ast::ASTNode* node) const
    {
        if (auto* funcCall = dynamic_cast<ast::FunctionCallNode*>(node)) {
            return inferFunctionCallType(funcCall);
        }

        if (auto* unaryOp = dynamic_cast<ast::UnaryOpNode*>(node)) {
            return inferUnaryOperationType(unaryOp);
        }

        if (auto* castExpr = dynamic_cast<ast::CastExpression*>(node)) {
            return inferCastType(castExpr);
        }

        if (auto* memberAccess = dynamic_cast<ast::MemberAccessNode*>(node)) {
            return inferMemberAccessType(memberAccess);
        }

        if (auto* superField = dynamic_cast<ast::SuperMemberAccessNode*>(node)) {
            return inferSuperFieldType(superField->getMemberName());
        }

        if (auto* methodCall = ast::nodes::classes::methodCallOf(node)) {
            return inferMethodCallType(methodCall);
        }

        if (auto* binOp = dynamic_cast<ast::BinaryOpNode*>(node)) {
            return inferBinaryOperationType(binOp);
        }

        if (auto* indexAccess = dynamic_cast<ast::nodes::expressions::IndexAccessNode*>(node)) {
            return inferIndexAccessType(indexAccess);
        }

        if (auto* ternary = dynamic_cast<ast::nodes::expressions::TernaryExpNode*>(node)) {
            return inferTernaryType(ternary);
        }

        // The promise is an object and so is its value: T in Promise<T> is a class.
        if (auto* awaitExpr = dynamic_cast<ast::nodes::expressions::AwaitExpression*>(node)) {
            if (auto* innerExpr = awaitExpr->getExpressionPtr()) {
                return inferExpressionType(innerExpr);
            }
        }

        return inferAssignmentType(node);
    }

    void TypeInferenceEngine::setGenericTypeBindingsStack(
        const std::vector<std::unordered_map<std::string, std::string>>* stack)
    {
        genericTypeBindingsStack = stack;
    }

    void TypeInferenceEngine::setResolvedFunctionCallTypes(
        const std::unordered_map<const ast::ASTNode*, std::string>* cache)
    {
        resolvedFunctionCallTypes = cache;
    }

    void TypeInferenceEngine::setCurrentClassContext(ast::ClassNode* classNode, bool instanceMethod,
                                                     bool staticMethod)
    {
        currentClassNode = classNode;
        inInstanceMethod = instanceMethod;
        inStaticMethod = staticMethod;
    }

    void TypeInferenceEngine::setNullNarrowingTracker(NullNarrowingTracker* tracker)
    {
        nullNarrowingTracker = tracker;
    }

    std::string TypeInferenceEngine::resolveGenericType(const std::string& typeName) const
    {
        if (!genericTypeBindingsStack || genericTypeBindingsStack->empty())
        {
            return typeName;
        }

        for (auto it = genericTypeBindingsStack->rbegin(); it != genericTypeBindingsStack->rend(); ++it)
        {
            auto found = it->find(typeName);
            if (found != it->end())
            {
                return found->second;
            }
        }

        return typeName;
    }
}
