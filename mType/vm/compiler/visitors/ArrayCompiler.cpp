#include "ArrayCompiler.hpp"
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
#include "BoxUnboxing.hpp"
#include "ExpectedTypeScope.hpp"
#include "GenericScopeHelper.hpp"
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
    }

    ArrayCompiler::ArrayCompiler(CompilerContext& context)
        : ctx(context)
    {
    }

    value::Value ArrayCompiler::compileArrayCreation(ast::ArrayCreationNode* node)
    {
        const auto& sizeExpressions = node->getSizeExpressions();
        size_t dimensionCount = node->getDimensionCount();

        // MYT-635: `new T[n]` for a type parameter T is plain object storage
        // (operand 1 = 1, as for literals). The run time resolves an element
        // class by name, so a class that happens to share the parameter's name
        // (a class `K` and HashMap's `new K[capacity]`) made a SoA array of that
        // class: its fresh slots are not null, and HashMap.put probed forever.
        const std::string elementTypeName = node->getElementTypeInfo().toString();
        const bool plainStorage = isTypeParamInScope(ctx, elementTypeName);

        if (dimensionCount == 1) {
            // Single-dimensional array: new Type[size]
            // Compile size expression and push onto stack
            sizeExpressions[0]->accept(ctx.visitor);  // Will need visitor delegation

            size_t typeNameIndex = ctx.program.getConstantPool().addString(elementTypeName);

            // Emit NEW_ARRAY with element type and source location
            if (plainStorage) {
                ctx.emitter.emitWithLocation(bytecode::OpCode::NEW_ARRAY, static_cast<uint64_t>(typeNameIndex),
                                             static_cast<uint64_t>(1), node);
            } else {
                ctx.emitter.emitWithLocation(bytecode::OpCode::NEW_ARRAY, static_cast<uint64_t>(typeNameIndex), node);
            }
        }
        else {
            // Multi-dimensional array: new Type[size1][size2]...
            size_t specifiedDimensions = 0;
            for (const auto& sizeExpr : sizeExpressions) {
                if (sizeExpr) {
                    sizeExpr->accept(ctx.visitor);  // Will need visitor delegation
                    specifiedDimensions++;
                }
            }

            size_t typeNameIndex = ctx.program.getConstantPool().addString(elementTypeName);

            // Emit NEW_ARRAY_MULTI with element type, total dimensions, and
            // specified dimensions; MYT-635: operand 3 = 1 for plain storage.
            std::vector<uint64_t> operands{
                static_cast<uint64_t>(typeNameIndex),
                static_cast<uint64_t>(dimensionCount),
                static_cast<uint64_t>(specifiedDimensions)
            };
            if (plainStorage) {
                operands.push_back(1);
            }
            ctx.emitter.emitWithLocation(bytecode::OpCode::NEW_ARRAY_MULTI, operands, node);
        }

        return std::monostate{};
    }

    value::Value ArrayCompiler::compileArrayLiteral(ast::ArrayLiteralNode* node)
    {
        validateLiteralElements(node);

        // MYT-606: built with its element type (it used to be "Object" for
        // every literal), so it answers isClassOf and casts like `new X[n]`.
        const std::string elementType = ArrayLiteralElementType(ctx).choose(node);

        ctx.emitter.emitWithLocation(bytecode::OpCode::PUSH_INT,
                       static_cast<uint64_t>(ctx.program.getConstantPool().addInteger(
                           static_cast<int64_t>(node->getElements().size()))), node);
        const size_t typeNameIndex = ctx.program.getConstantPool().addString(elementType);
        if (ArrayLiteralElementType::isPrimitiveElement(elementType))
        {
            ctx.emitter.emitWithLocation(bytecode::OpCode::NEW_ARRAY, static_cast<uint64_t>(typeNameIndex), node);
        }
        else
        {
            // Operand 1 = 1: plain object storage, never SoA. A literal's
            // elements are often existing objects, and SoA copies their fields
            // on store, so `a[0]` would stop being `n`. Literals used to be
            // "Object" arrays, which keep identity; the JIT never builds SoA.
            ctx.emitter.emitWithLocation(bytecode::OpCode::NEW_ARRAY, static_cast<uint64_t>(typeNameIndex),
                                         static_cast<uint64_t>(1), node);
        }

        emitLiteralElements(node, elementType);
        // Array reference is still on stack
        return std::monostate{};
    }

    void ArrayCompiler::validateLiteralElements(ast::ArrayLiteralNode* node)
    {
        const auto& elements = node->getElements();
        size_t elementCount = elements.size();
        if (elementCount > 0) {
            std::string expectedType;
            bool isFirstElement = true;
            for (size_t i = 0; i < elementCount; ++i) {
                std::string currentType = literalElementKind(elements[i].get());
                if (isFirstElement) {
                    expectedType = currentType;
                    isFirstElement = false;
                } else {
                    // Check for null in primitive arrays
                    if (currentType == "null" && (expectedType == "int" || expectedType == "float" ||
                                                   expectedType == "bool" || expectedType == "string")) {
                        throw errors::TypeException(
                            "Array literal cannot contain null in primitive array (expected '" + expectedType + "')",
                            node->getLocation()
                        );
                    }

                    // Type compatibility checks
                    if (currentType != "null" && currentType != "unknown" && expectedType != "unknown") {
                        if (currentType != expectedType) {
                            // Allow int/float mixing
                            if ((currentType == "int" && expectedType == "float") ||
                                (currentType == "float" && expectedType == "int")) {
                                // int/float mixing is allowed
                            }
                            // Allow all object types in array literals - compatibility is
                            // validated at declaration level by TypeValidator
                            else if (currentType.substr(0, 7) == "object:" && expectedType.substr(0, 7) == "object:") {
                                continue;
                            }
                            else {
                                // Type mismatch error
                                throw errors::TypeException(
                                    "Array literal type mismatch: expected '" + expectedType +
                                    "' but got '" + currentType + "' at index " + std::to_string(i),
                                    node->getLocation()
                                );
                            }
                        }
                    }
                }
            }
        }
    }

    void ArrayCompiler::emitLiteralElements(ast::ArrayLiteralNode* node, const std::string& elementType)
    {
        // Each element compiles under its own element type (a nested literal
        // then takes the inner array type), not the whole array's type.
        const auto elementContext = ExpectedTypeScope::forArrayElement(elementType);
        const auto& elements = node->getElements();
        for (size_t i = 0; i < elements.size(); ++i) {
            ctx.emitter.emitWithLocation(bytecode::OpCode::DUP, node);  // Duplicate array reference
            ctx.emitter.emitWithLocation(bytecode::OpCode::PUSH_INT,
                           static_cast<uint64_t>(ctx.program.getConstantPool().addInteger(static_cast<int64_t>(i))), node);
            {
                ExpectedTypeScope scope(ctx, elementContext);
                elements[i]->accept(ctx.visitor);
            }
            // MYT-606: an int element of a float literal is stored as a float.
            NumericWidening::widenTo(ctx, elementType, elements[i].get());
            ctx.emitter.emitWithLocation(bytecode::OpCode::ARRAY_SET, node);
        }
    }

    value::Value ArrayCompiler::compileIndexAccess(ast::IndexAccessNode* node)
    {
        // Compile array/collection expression
        node->getCollection()->accept(ctx.visitor);  // Will need visitor delegation

        // Compile index expression
        node->getIndex()->accept(ctx.visitor);  // Will need visitor delegation

        // Emit ARRAY_GET to retrieve element with source location
        ctx.emitter.emitWithLocation(bytecode::OpCode::ARRAY_GET, node);

        return std::monostate{};
    }

    value::Value ArrayCompiler::compileIndexAssignment(ast::IndexAssignmentNode* node)
    {
        // Compile array/collection expression
        node->getObject()->accept(ctx.visitor);  // Will need visitor delegation

        // Compile index expression
        node->getIndex()->accept(ctx.visitor);  // Will need visitor delegation

        const std::string elementType = indexedElementType(node->getObject());
        VoidValueCheck::requireValue(ctx, node->getValue());  // MYT-612

        // PHASE 4: auto-boxing (primitive value to Box array element)
        if (!tryEmitAutoBoxedElement(node, elementType))
        {
            validateElementStore(node, elementType);
            {
                // MYT-606: a literal row takes the row type (`grid[0] = [1, 2]`).
                ExpectedTypeScope scope(ctx, ExpectedTypeScope::forArrayLiteral(node->getValue(), elementType));
                node->getValue()->accept(ctx.visitor);
            }
            // MYT-649: `a[i] = boxed` on a string[] stores the string.
            BoxUnboxing::unboxTo(ctx, elementType, node->getValue());
            // MYT-606: `a[i] = 3` on a float[] stores a float.
            NumericWidening::widenTo(ctx, elementType, node->getValue());
        }

        // Emit ARRAY_SET to store element with source location
        ctx.emitter.emitWithLocation(bytecode::OpCode::ARRAY_SET, node);

        return std::monostate{};
    }

    std::string ArrayCompiler::indexedElementType(ast::ASTNode* arrayNode)
    {
        if (ctx.typeInference.inferExpressionType(arrayNode) != value::ValueType::ARRAY)
        {
            return "";
        }
        std::string arrayClassName = ctx.typeInference.inferExpressionClassName(arrayNode);
        // Element type of the array ("Int[]" -> "Int"). MYT-599: peel a
        // trailing `[]` only, so "Box<Int[]>[]" gives "Box<Int[]>". MYT-600:
        // peel ONE dimension, so the element of "Num[][]" is "Num[]".
        if (!::types::TypeConversionUtils::hasArraySuffix(arrayClassName))
        {
            return "";
        }
        return ::types::TypeConversionUtils::peelArrayDimension(arrayClassName);
    }

    bool ArrayCompiler::tryEmitAutoBoxedElement(ast::IndexAssignmentNode* node, const std::string& elementType)
    {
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

    void ArrayCompiler::validateElementStore(ast::IndexAssignmentNode* node, const std::string& elementType)
    {
        // Type validation: ensure value is compatible with array element type.
        // Only object and array elements are validated (not primitives).
        if (elementType.empty())
        {
            return;
        }
        value::ValueType valueType = ctx.typeInference.inferExpressionType(node->getValue());
        bool isPrimitiveArray = (elementType == "int" || elementType == "float" ||
                                elementType == "bool" || elementType == "string");
        if (isPrimitiveArray)
        {
            // MYT-649: a primitive element takes the assignment rule of a
            // variable of its type (`string[]` took any value: an object, an
            // int, another array). int -> float widens, a box is unboxed by
            // compileIndexAssignment, null goes only into a string.
            ctx.typeValidator.validateAssignment(
                ::types::TypeConversionUtils::stringToValueType(elementType), "",
                valueType, ctx.typeInference.inferExpressionClassName(node->getValue()),
                ctx.typeInference.isEffectivelyNullLiteral(node->getValue()), node->getLocation());
            return;
        }
        // MYT-600: a row of `Num[][]` is an array; rows are
        // validated too (`grid[0] = new Num(1)` used to compile).
        value::ValueType elementValueType = ::types::TypeConversionUtils::hasArraySuffix(elementType)
            ? value::ValueType::ARRAY : value::ValueType::OBJECT;

        if (!isPrimitiveArray &&
            (valueType == value::ValueType::OBJECT || valueType == value::ValueType::ARRAY))
        {
            std::string valueClassName = ctx.typeInference.inferExpressionClassName(node->getValue());
            bool isNullValue = ctx.typeInference.isEffectivelyNullLiteral(node->getValue());
            // Use TypeValidator to check if value type is compatible with element type
            ctx.typeValidator.validateAssignment(
                elementValueType, elementType,           // Expected: array element type
                valueType, valueClassName,               // Actual: value being assigned
                isNullValue, node->getLocation()
            );
        }
    }
}

