#include "ArrayCompiler.hpp"
#include "ArrayOperand.hpp"
#include "CompoundRead.hpp"
#include "ElementRead.hpp"
#include "ElementTarget.hpp"
#include "NullableValueCheck.hpp"
#include "../types/NullableSpelling.hpp"
#include "../types/NullFlowPreview.hpp"
#include "VoidValueCheck.hpp"
#include <cstddef>
#include <cstdint>
#include "../../bytecode/OpCode.hpp"
#include "../../../ast/nodes/expressions/IntegerNode.hpp"
#include "../../../ast/nodes/expressions/FloatNode.hpp"
#include "../../../ast/nodes/expressions/StringNode.hpp"
#include "../../../ast/nodes/expressions/BoolNode.hpp"
#include "../../../ast/nodes/expressions/NullNode.hpp"
#include "../../../ast/nodes/classes/NewNode.hpp"
#include "../../../errors/TypeException.hpp"
#include "../../../types/TypeDescriptors.hpp"
#include "../../../types/TypeConversionUtils.hpp"
#include "ArrayLiteralElementType.hpp"
#include "ArrayLiteralRetype.hpp"
#include "GenericScopeHelper.hpp"
#include "BoxUnboxing.hpp"
#include "ConditionalBranches.hpp"
#include "IntOperand.hpp"
#include "ExpectedTypeScope.hpp"
#include "NumericWidening.hpp"

namespace vm::compiler::visitors
{
    namespace
    {
        // The syntactic kind of an array-literal element for the literal's own
        // consistency check: "int", "float", "string", "bool", "null",
        // "object:<Class>" for a `new`, or "unknown".
        std::string literalElementKind(ast::ASTNode* element)
        {
            if (dynamic_cast<ast::IntegerNode*>(element)) return "int";
            if (dynamic_cast<ast::FloatNode*>(element)) return "float";
            if (dynamic_cast<ast::StringNode*>(element)) return "string";
            if (dynamic_cast<ast::BoolNode*>(element)) return "bool";
            if (dynamic_cast<ast::NullNode*>(element)) return "null";
            if (auto* newNode = dynamic_cast<ast::NewNode*>(element)) return "object:" + newNode->getClassName();
            return "unknown";
        }

        // MYT-749: an array does not know at run time that it may hold null.
        std::string runTimeElementType(const std::string& declared)
        {
            using ::types::TypeConversionUtils;
            return TypeConversionUtils::eraseNullableArguments(TypeConversionUtils::stripNullable(declared));
        }
    }

    ArrayCompiler::ArrayCompiler(CompilerContext& context)
        : ctx(context)
    {
    }

    value::Value ArrayCompiler::compileArrayCreation(ast::ArrayCreationNode* node)
    {
        const auto& sizeExpressions = node->getSizeExpressions();
        size_t dimensionCount = node->getDimensionCount();

        const std::string elementTypeName = runTimeElementType(node->getElementTypeInfo().toString());

        if (dimensionCount == 1) {
            // Single-dimensional array: new Type[size]
            // Compile size expression and push onto stack
            IntOperand::compile(ctx, sizeExpressions[0].get(), "Array size");

            emitNewArray(elementTypeName, node);
        }
        else {
            // Multi-dimensional array: new Type[size1][size2]...
            size_t specifiedDimensions = 0;
            for (const auto& sizeExpr : sizeExpressions) {
                if (sizeExpr) {
                    IntOperand::compile(ctx, sizeExpr.get(), "Array size");
                    specifiedDimensions++;
                }
            }

            size_t typeNameIndex = ctx.program.getConstantPool().addString(markTypeParameters(ctx, elementTypeName));

            // Emit NEW_ARRAY_MULTI with element type, total dimensions, and
            // specified dimensions
            ctx.emitter.emitWithLocation(bytecode::OpCode::NEW_ARRAY_MULTI, static_cast<uint64_t>(typeNameIndex),
                                         static_cast<uint64_t>(dimensionCount),
                                         static_cast<uint64_t>(specifiedDimensions), node);
        }

        return std::monostate{};
    }

    value::Value ArrayCompiler::compileArrayLiteral(ast::ArrayLiteralNode* node)
    {
        // MYT-606: built with its element type (it used to be "Object" for
        // every literal), so it answers isClassOf and casts like `new X[n]`.
        const std::string declared = ArrayLiteralElementType(ctx).choose(node);
        const std::string elementType = ::types::TypeConversionUtils::stripNullable(declared);
        validateLiteralElements(node, elementType);
        requireNonNullElements(node, declared);

        ctx.emitter.emitWithLocation(bytecode::OpCode::PUSH_INT,
                       static_cast<uint64_t>(ctx.program.getConstantPool().addInteger(
                           static_cast<int64_t>(node->getElements().size()))), node);
        emitNewArray(elementType, node);

        emitLiteralElements(node, elementType);
        // Array reference is still on stack
        return std::monostate{};
    }

    // MYT-749: `Int[] a = [one, maybe]` with an `Int? maybe` is refused.
    void ArrayCompiler::requireNonNullElements(ast::ArrayLiteralNode* node, const std::string& elementType)
    {
        const bool takesNull = ::types::TypeConversionUtils::isNullableType(elementType) ||
            typeParamInScopeMayBeNullable(ctx, elementType);
        types::NullFlowPreview flow(&ctx.nullNarrowing, ctx.typeInference);
        for (const auto& element : node->getElements())
        {
            ElementRead::setTakesNull(element.get(), takesNull);
            if (!takesNull && !types::NullableSpelling::isPrimitive(elementType) &&
                ctx.typeInference.inferExpressionNullable(element.get()))
            {
                throw errors::TypeException("Cannot store a value that may be null in an element of '" + elementType +
                                                "[]'. Declare the array as " +
                                                types::NullableSpelling::ofArray(elementType) + ".",
                                            element->getLocation());
            }
            flow.evaluate(element.get());
        }
    }

    void ArrayCompiler::emitNewArray(const std::string& elementType, ast::ASTNode* node)
    {
        const uint64_t typeNameIndex =
            ctx.program.getConstantPool().addString(markTypeParameters(ctx, runTimeElementType(elementType)));
        // The second operand says that the element type names a type parameter:
        // what that stands for is looked up when it runs.
        if (mentionsTypeParamInScope(ctx, elementType)) {
            ctx.emitter.emitWithLocation(bytecode::OpCode::NEW_ARRAY, typeNameIndex, uint64_t{1}, node);
        } else {
            ctx.emitter.emitWithLocation(bytecode::OpCode::NEW_ARRAY, typeNameIndex, node);
        }
    }

    void ArrayCompiler::validateLiteralElements(ast::ArrayLiteralNode* node, const std::string& elementType)
    {
        using ::types::TypeConversionUtils;
        // The first element that is not null says what the others have to be.
        std::string expectedType;
        bool hasNull = false;
        const auto& elements = node->getElements();
        for (size_t i = 0; i < elements.size(); ++i) {
            const std::string currentType = literalElementKind(elements[i].get());
            hasNull = hasNull || currentType == "null";
            if (expectedType.empty() && currentType != "null") {
                expectedType = currentType;
            }
            // `[1, null]` fits an `Int[]`, which holds boxes.
            if (hasNull && ArrayLiteralElementType::isPrimitiveElement(expectedType) &&
                !TypeConversionUtils::isBoxClassFor(TypeConversionUtils::stringToValueType(expectedType), elementType)) {
                throw errors::TypeException(
                    "Array literal cannot contain null in primitive array (expected '" + expectedType + "')",
                    node->getLocation()
                );
            }
            if (currentType == "null" || currentType == "unknown" || expectedType == "unknown" ||
                currentType == expectedType) {
                continue;
            }
            const auto isNumber = [](const std::string& kind) { return kind == "int" || kind == "float"; };
            const auto isObject = [](const std::string& kind) { return kind.rfind("object:", 0) == 0; };
            // Two classes: the array type the literal is used as decides (TypeValidator).
            if (!(isNumber(currentType) && isNumber(expectedType)) &&
                !(isObject(currentType) && isObject(expectedType))) {
                throw errors::TypeException(
                    "Array literal type mismatch: expected '" + expectedType +
                    "' but got '" + currentType + "' at index " + std::to_string(i),
                    node->getLocation()
                );
            }
        }
    }

    void ArrayCompiler::emitLiteralElements(ast::ArrayLiteralNode* node, const std::string& elementType)
    {
        // Each element compiles under its own element type (a nested literal
        // then takes the inner array type), not the whole array's type.
        const auto& elements = node->getElements();
        for (size_t i = 0; i < elements.size(); ++i) {
            ctx.emitter.emitWithLocation(bytecode::OpCode::DUP, node);  // Duplicate array reference
            ctx.emitter.emitWithLocation(bytecode::OpCode::PUSH_INT,
                           static_cast<uint64_t>(ctx.program.getConstantPool().addInteger(static_cast<int64_t>(i))), node);
            {
                ExpectedTypeScope scope(ctx, ExpectedTypeScope::forArrayElement(ctx, elements[i].get(), elementType));
                ctx.typeInference.keepNullness(elements[i].get());
                elements[i]->accept(ctx.visitor);
            }
            // An `Int[]` holds boxes, also when it is written `[1, 2]`.
            // MYT-606: an int element of a float literal is stored as a float.
            if (!BoxUnboxing::boxTo(ctx, elementType, elements[i].get()))
            {
                BoxUnboxing::unboxTo(ctx, elementType, elements[i].get());
                NumericWidening::widenTo(ctx, elementType, elements[i].get());
            }
            ctx.emitter.emitWithLocation(bytecode::OpCode::ARRAY_SET, node);
        }
    }

    value::Value ArrayCompiler::compileIndexAccess(ast::IndexAccessNode* node)
    {
        if (CompoundRead::emitFor(ctx, node))
        {
            return std::monostate{};
        }

        ArrayOperand::compile(ctx, node->getCollection());

        // Compile index expression
        IntOperand::compile(ctx, node->getIndex(), "Array index");
        ElementRead::emit(ctx, node, node);

        return std::monostate{};
    }

    value::Value ArrayCompiler::compileIndexAssignment(ast::IndexAssignmentNode* node)
    {
        ast::ASTNode* read = node->getCompoundRead();
        const ElementTarget target(ctx, node, read, [&] {
            ElementRead::emit(ctx, dynamic_cast<ast::IndexAccessNode*>(read), read);
        });

        ArrayOperand::compile(ctx, node->getObject());
        target.keepArray();

        // Compile index expression
        IntOperand::compile(ctx, node->getIndex(), "Array index");
        target.keepIndex();

        const std::string elementType = ElementRead::elementType(ctx, node->getObject());
        ElementRead::setTakesNull(node->getValue(), ::types::TypeConversionUtils::isNullableType(elementType) ||
                                                        typeParamInScopeMayBeNullable(ctx, elementType));
        VoidValueCheck::requireValue(ctx, node->getValue());  // MYT-612

        ConditionalBranches::forEach(ctx, node->getValue(), node->getLocation(),
                                     [&](ast::ASTNode* value, const ast::SourceLocation& location) {
                                         validateElementStore(elementType, value, location);
                                     });

        // PHASE 4: auto-boxing (primitive value to Box array element)
        if (!tryEmitAutoBoxedElement(node, elementType))
        {
            {
                // MYT-606: a literal row takes the row type (`grid[0] = [1, 2]`).
                ExpectedTypeScope scope(ctx, ExpectedTypeScope::forOwnTarget(ctx, node->getValue(), elementType));
                ctx.typeInference.keepNullness(node->getValue());
                node->getValue()->accept(ctx.visitor);
            }
            // MYT-649: `a[i] = boxed` on a string[] stores the string.
            BoxUnboxing::unboxTo(ctx, elementType, node->getValue());
            // MYT-606: `a[i] = 3` on a float[] stores a float.
            NumericWidening::widenTo(ctx, elementType, node->getValue());
        }

        // Emit ARRAY_SET to store element with source location
        target.emitStore([&] { ctx.emitter.emitWithLocation(bytecode::OpCode::ARRAY_SET, node); });

        return std::monostate{};
    }

    bool ArrayCompiler::tryEmitAutoBoxedElement(ast::IndexAssignmentNode* node, const std::string& declaredElementType)
    {
        const std::string elementType = ::types::TypeConversionUtils::stripNullable(declaredElementType);
        value::ValueType valueType = ctx.typeInference.inferExpressionType(node->getValue());
        if (!((elementType == "Int" && valueType == value::ValueType::INT) ||
              (elementType == "Float" && valueType == value::ValueType::FLOAT) ||
              (elementType == "Bool" && valueType == value::ValueType::BOOL) ||
              (elementType == "String" && valueType == value::ValueType::STRING)))
        {
            return false;
        }

        // Auto-box: compile value, then wrap in NEW_OBJECT or NEW_VALUE_OBJECT
        node->getValue()->accept(ctx.visitor);
        size_t classNameIndex = ctx.program.getConstantPool().addString(elementType);
        auto boxClassDef = ctx.env->findClass(elementType);
        bool boxIsValue = boxClassDef && boxClassDef->isValueClass();
        if (boxIsValue) {
            ctx.emitter.emitWithLocation(bytecode::OpCode::NEW_VALUE_OBJECT,
                                         static_cast<uint64_t>(classNameIndex),
                                         1u, node->getValue());
            ctx.emitter.emitWithLocation(bytecode::OpCode::OBJECT_TO_VALUE, node->getValue());
        } else {
            ctx.emitter.emitWithLocation(bytecode::OpCode::NEW_OBJECT,
                                         static_cast<uint64_t>(classNameIndex),
                                         1u, node->getValue());
        }
        return true;
    }

    void ArrayCompiler::validateElementStore(const std::string& declaredElementType, ast::ASTNode* value,
                                             const ast::SourceLocation& location)
    {
        const bool takesNull = ::types::TypeConversionUtils::isNullableType(declaredElementType);
        const std::string elementType = ::types::TypeConversionUtils::stripNullable(declaredElementType);
        // Type validation: ensure value is compatible with array element type.
        // Only object and array elements are validated (not primitives).
        if (elementType.empty())
        {
            return;
        }
        const bool isRow = ::types::TypeConversionUtils::hasArraySuffix(elementType);
        if (!takesNull && !isRow && ctx.typeInference.isEffectivelyNullLiteral(value))
        {
            NullableValueCheck::requireNonNullElement(ctx, value, elementType, location);
        }
        if (types::NullableSpelling::isPrimitive(elementType))
        {
            validatePrimitiveElementStore(elementType, value, location);
            return;
        }
        const value::ValueType valueType = ctx.typeInference.inferExpressionType(value);
        // MYT-600: a row of `Num[][]` is an array; rows are
        // validated too (`grid[0] = new Num(1)` used to compile).
        value::ValueType elementValueType = isRow ? value::ValueType::ARRAY : value::ValueType::OBJECT;

        // MYT-734: a primitive is checked too: an int was stored in an array of
        // any class.
        const bool isBoxed = elementValueType == value::ValueType::OBJECT &&
            ctx.typeInference.givesBoxFor(value, elementType);
        if (valueType != value::ValueType::VOID && !isBoxed)
        {
            // `rows[1] = [1, 2]` in an Int[][] stores an Int[].
            const std::string valueClassName = retypeArrayLiteralForTarget(
                ctx, value, elementType, ctx.typeInference.classNameFor(value, elementType), location);
            bool isNullValue = ctx.typeInference.isEffectivelyNullLiteral(value);
            // Use TypeValidator to check if value type is compatible with element type
            ctx.typeValidator.validateAssignment(
                elementValueType, elementType,           // Expected: array element type
                valueType, valueClassName,               // Actual: value being assigned
                isNullValue, location, takesNull || typeParamInScopeMayBeNullable(ctx, elementType)
            );
        }
        if (!takesNull)
        {
            NullableValueCheck::requireNonNullElement(ctx, value, elementType, location);
        }
    }

    // MYT-649: a primitive element takes the assignment rule of a variable of
    // its type (`string[]` took any value: an object, an int, another array).
    // int -> float widens, a box is unboxed by compileIndexAssignment, null goes
    // into none of them (MYT-720).
    void ArrayCompiler::validatePrimitiveElementStore(const std::string& elementType, ast::ASTNode* value,
                                                      const ast::SourceLocation& location)
    {
        ctx.typeValidator.validateAssignment(
            ::types::TypeConversionUtils::stringToValueType(elementType), "",
            ctx.typeInference.inferExpressionType(value), ctx.typeInference.inferExpressionClassName(value),
            /*isNullValue*/ false, location);
        NullableValueCheck::requireNonNullElement(ctx, value, elementType, location);
    }
}

