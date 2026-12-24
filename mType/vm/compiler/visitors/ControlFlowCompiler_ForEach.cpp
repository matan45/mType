#include "ControlFlowCompiler.hpp"
#include "FieldAccessEmitter.hpp"
#include "../types/NullAssignmentScan.hpp"
#include <cstddef>
#include <cstdint>
#include "StatementCleanup.hpp"
#include "ForEachSource.hpp"
#include "../../bytecode/OpCode.hpp"
#include "../../../ast/nodes/expressions/VariableNode.hpp"
#include "../../../ast/nodes/classes/MethodCallNode.hpp"
#include "../../../errors/TypeException.hpp"
#include "../../../types/TypeConversionUtils.hpp"
#include "../../../constants/StdlibContract.hpp"

namespace vm::compiler::visitors
{
    namespace stdlib = ::constants::stdlib;

    namespace
    {
        // MYT-612: the frame-relative slot of the local just declared, as the
        // other statements emit it. The for-each emitted the tracker's
        // absolute slot, which is the relative one only while the frame
        // starts at slot 0: in a function compiled after one whose lambdas
        // kept their slots, its loop variable and counters went to the wrong
        // slots.
        size_t lastDeclaredSlot(CompilerContext& ctx)
        {
            size_t slot = ctx.variableTracker.getNextLocalSlot() - 1;
            if (ctx.functionFrameManager.isInFunction())
            {
                slot -= ctx.functionFrameManager.currentFrame().localStartSlot;
            }
            return slot;
        }

        // Pops a value and jumps if it is null.
        size_t emitIsNullJump(CompilerContext& ctx, ast::ForEachNode* node)
        {
            ctx.emitter.emitWithLocation(bytecode::OpCode::PUSH_NULL, node);
            ctx.emitter.emitWithLocation(bytecode::OpCode::EQ, node);
            return ctx.emitter.emitJump(bytecode::OpCode::JUMP_IF_TRUE);
        }

        // Stores the iterator of a list whose class overrides iterator() and
        // makes the length 0; stores null for any other list.
        size_t emitOverriddenIterator(CompilerContext& ctx, size_t listSlot, size_t lengthSlot,
                                      ast::ForEachNode* node)
        {
            ctx.emitter.emitWithLocation(bytecode::OpCode::LOAD_LOCAL, static_cast<uint64_t>(listSlot), node);
            ctx.emitter.emitWithLocation(bytecode::OpCode::GET_ITERATOR, uint64_t{1}, node);
            ctx.variableTracker.declareLocal("__foreach_iterator__", value::ValueType::OBJECT, "");
            ctx.functionFrameManager.updateMaxLocalSlot(ctx.variableTracker.getNextLocalSlot());
            const size_t iteratorSlot = lastDeclaredSlot(ctx);
            ctx.emitter.emitWithLocation(bytecode::OpCode::STORE_LOCAL, static_cast<uint64_t>(iteratorSlot), node);

            const size_t indexed = emitIsNullJump(ctx, node);
            ctx.emitter.emitWithLocation(bytecode::OpCode::PUSH_INT,
                           static_cast<uint64_t>(ctx.program.getConstantPool().addInteger(0)), node);
            ctx.emitter.emitWithLocation(bytecode::OpCode::STORE_LOCAL, static_cast<uint64_t>(lengthSlot), node);
            ctx.emitter.emitWithLocation(bytecode::OpCode::POP, node);
            ctx.emitter.patchJump(indexed);
            return iteratorSlot;
        }

        struct IteratorStep
        {
            size_t noIterator;  // the array is done: nothing to close
            size_t atEnd;
            size_t bodyJump;
        };

        // What the loop does once its counter is at the length: leave, or take
        // the next element of an overridden iterator into the loop variable.
        IteratorStep emitIteratorStep(CompilerContext& ctx, size_t iteratorSlot, size_t loopVarSlot,
                                      ast::ForEachNode* node)
        {
            ctx.emitter.emitWithLocation(bytecode::OpCode::LOAD_LOCAL, static_cast<uint64_t>(iteratorSlot), node);
            const size_t noIterator = emitIsNullJump(ctx, node);
            ctx.emitter.emitWithLocation(bytecode::OpCode::LOAD_LOCAL, static_cast<uint64_t>(iteratorSlot), node);
            ctx.emitter.emitWithLocation(bytecode::OpCode::ITERATOR_HAS_NEXT, node);
            const size_t atEnd = ctx.emitter.emitJump(bytecode::OpCode::JUMP_IF_FALSE);
            ctx.emitter.emitWithLocation(bytecode::OpCode::LOAD_LOCAL, static_cast<uint64_t>(iteratorSlot), node);
            ctx.emitter.emitWithLocation(bytecode::OpCode::ITERATOR_NEXT, node);
            ctx.emitter.emitWithLocation(bytecode::OpCode::STORE_LOCAL, static_cast<uint64_t>(loopVarSlot), node);
            ctx.emitter.emitWithLocation(bytecode::OpCode::POP, node);
            return {noIterator, atEnd, ctx.emitter.emitJump(bytecode::OpCode::JUMP)};
        }
    }

    value::Value ControlFlowCompiler::compileForEach(ast::ForEachNode* node)
    {
        // MYT-608: what the loop assigns is unknown at its next iteration.
        types::NullAssignmentScan::invalidateLoop(ctx.nullNarrowing, {node->getBody()});
        std::string varName = node->getVariableName();
        value::ValueType varType = node->getVariableType();
        const auto& varTypeInfo = node->getVariableTypeInfo();
        std::string varClassName;
        if (varTypeInfo.baseType == value::ValueType::OBJECT && !varTypeInfo.className.empty()) {
            varClassName = varTypeInfo.className;
        }
        // MYT-612: `for (Box? b : boxes)` declares a nullable variable; the
        // `?` used to be dropped, so `b.value` compiled without a null check.
        const bool varNullable = varTypeInfo.isNullable;

        ctx.variableTracker.beginScope();

        // Evaluate collection
        node->getCollection()->accept(ctx.visitor);

        // Determine if we're iterating over an array or a collection.
        // Array indicators: explicit ARRAY type, the source's shape (an
        // indexed element or a toArray() call of array type, see
        // foreachSource::shapeSaysArray), an ARRAY-typed local, or "[]" in
        // the inferred type name.

        bool isArrayFromTypeInfo = (varType == value::ValueType::ARRAY);

        bool isArrayType = isArrayFromTypeInfo || foreachSource::shapeSaysArray(ctx, node->getCollection());

        // Check if the collection is a variable and look up its type
        if (auto varNode = dynamic_cast<ast::nodes::expressions::VariableNode*>(node->getCollection()))
        {
            std::string varName = varNode->getName();

            const auto& locals = ctx.variableTracker.getLocals();
            for (const auto& local : locals)
            {
                if (local.name == varName)
                {
                    if (local.type == value::ValueType::ARRAY)
                    {
                        isArrayType = true;
                    }
                    break;
                }
            }
        }

        std::string collectionClassNameForFastPath = foreachSource::typeName(ctx, node->getCollection());

        // Also check if type inference reports this as an array type (e.g., "T[]", "Int[]", "String[]")
        // MYT-599: `ArrayList<Num[]>` is a list, not an array.
        if (!isArrayType && ::types::TypeConversionUtils::hasArraySuffix(collectionClassNameForFastPath)) {
            isArrayType = true;
        }

        // MYT-620: a source of unknown type takes the iterator loop, with
        // nothing to check at compile time (see foreachSource::isUntyped).
        const bool untypedSource = !isArrayType && foreachSource::isUntyped(ctx, node->getCollection());
        if (untypedSource) {
            collectionClassNameForFastPath.clear();
        } else if (!isArrayType) {
            collectionClassNameForFastPath =
                foreachSource::iterableBoundOfTypeParameter(ctx, collectionClassNameForFastPath, node);
        }

        std::string collectionBaseClassName = collectionClassNameForFastPath;
        size_t collectionGenericStart = collectionBaseClassName.find('<');
        if (collectionGenericStart != std::string::npos) {
            collectionBaseClassName = collectionBaseClassName.substr(0, collectionGenericStart);
        }
        bool isArrayListType = !isArrayType && collectionBaseClassName == stdlib::arrayList::NAME;

        if (!isArrayType && !untypedSource) {
            std::string collectionClassName = collectionClassNameForFastPath;
            if (collectionClassName.empty()) {
                collectionClassName = "Object";
            }

            std::string loopVarTypeName;
            if (varTypeInfo.baseType == value::ValueType::OBJECT && !varTypeInfo.className.empty()) {
                loopVarTypeName = varTypeInfo.className;
            } else {
                loopVarTypeName = varTypeInfo.toString();
            }

            try {
                ctx.typeValidator.validateAndExtractIterableElementType(
                    collectionClassName,
                    loopVarTypeName,
                    node->getLocation()
                );
            } catch (const errors::TypeException& e) {
                throw errors::TypeException(e.what(), node->getLocation());
            }
        }

        foreachSource::requireNonNullElement(ctx, collectionClassNameForFastPath, *node);

        if (isArrayType) {
            foreachSource::requireArrayElement(ctx, collectionClassNameForFastPath, node);
            // === ARRAY FAST PATH ===
            // Counter-based iteration with ARRAY_GET.

            // Store collection in local. STORE_LOCAL re-pushes the stored value
            // (see VariableExecutor::handleStoreLocal), so each setup store
            // here needs a POP to keep the operand stack clean — without it,
            // foreach loops leak setup values across every iteration and OSR
            // can't tier them up.
            ctx.variableTracker.declareLocal("__foreach_array__", value::ValueType::OBJECT, "");
            ctx.functionFrameManager.updateMaxLocalSlot(ctx.variableTracker.getNextLocalSlot());
            size_t arraySlot = lastDeclaredSlot(ctx);
            ctx.emitter.emitWithLocation(bytecode::OpCode::STORE_LOCAL, static_cast<uint64_t>(arraySlot), node);
            ctx.emitter.emitWithLocation(bytecode::OpCode::POP, node);

            // Get array length
            ctx.emitter.emitWithLocation(bytecode::OpCode::LOAD_LOCAL, static_cast<uint64_t>(arraySlot), node);
            ctx.emitter.emitWithLocation(bytecode::OpCode::ARRAY_LENGTH, node);
            ctx.program.setLastInstructionFlags(bytecode::BytecodeProgram::INSTR_FLAG_LOOP_SOURCE);

            // Store length in local
            ctx.variableTracker.declareLocal("__foreach_length__", value::ValueType::INT, "");
            ctx.functionFrameManager.updateMaxLocalSlot(ctx.variableTracker.getNextLocalSlot());
            size_t lengthSlot = lastDeclaredSlot(ctx);
            ctx.emitter.emitWithLocation(bytecode::OpCode::STORE_LOCAL, static_cast<uint64_t>(lengthSlot), node);
            ctx.emitter.emitWithLocation(bytecode::OpCode::POP, node);

            // Initialize counter
            ctx.emitter.emitWithLocation(bytecode::OpCode::PUSH_INT,
                           static_cast<uint64_t>(ctx.program.getConstantPool().addInteger(0)), node);
            ctx.variableTracker.declareLocal("__foreach_counter__", value::ValueType::INT, "");
            ctx.functionFrameManager.updateMaxLocalSlot(ctx.variableTracker.getNextLocalSlot());
            size_t counterSlot = lastDeclaredSlot(ctx);
            ctx.emitter.emitWithLocation(bytecode::OpCode::STORE_LOCAL, static_cast<uint64_t>(counterSlot), node);
            ctx.emitter.emitWithLocation(bytecode::OpCode::POP, node);

            ctx.emitter.emitWithLocation(bytecode::OpCode::LOOP_START, node);

            // Loop start
            size_t loopStart = ctx.program.getCurrentOffset();
            ctx.emitter.emitWithLocation(bytecode::OpCode::LOAD_LOCAL, static_cast<uint64_t>(counterSlot), node);
            ctx.emitter.emitWithLocation(bytecode::OpCode::LOAD_LOCAL, static_cast<uint64_t>(lengthSlot), node);
            ctx.emitter.emitWithLocation(bytecode::OpCode::LT, node);

            size_t exitJump = ctx.emitter.emitJump(bytecode::OpCode::JUMP_IF_FALSE);

            // Get current element
            ctx.emitter.emitWithLocation(bytecode::OpCode::LOAD_LOCAL, static_cast<uint64_t>(arraySlot), node);
            ctx.emitter.emitWithLocation(bytecode::OpCode::LOAD_LOCAL, static_cast<uint64_t>(counterSlot), node);
            ctx.emitter.emitWithLocation(bytecode::OpCode::ARRAY_GET, node);
            foreachSource::convertArrayElement(ctx, collectionClassNameForFastPath, node);

            // Store in loop variable (per-iter — needs POP for STORE_LOCAL re-push)
            ctx.variableTracker.declareLocal(varName, varType, varClassName, varNullable);
            ctx.functionFrameManager.updateMaxLocalSlot(ctx.variableTracker.getNextLocalSlot());
            size_t loopVarSlot = lastDeclaredSlot(ctx);
            ctx.emitter.emitWithLocation(bytecode::OpCode::STORE_LOCAL, static_cast<uint64_t>(loopVarSlot), node);
            ctx.emitter.emitWithLocation(bytecode::OpCode::POP, node);

            // Enter loop context
            size_t continueTarget = ctx.program.getCurrentOffset();
            ctx.loopManager.enterLoop(loopStart, continueTarget);

            // Compile body
            // MYT-271: braceless foreach-bodies need the same cleanup as braced.
            if (node->getBody()) {
                statementCleanup::compileStatement(ctx, node->getBody());
            }

            // `continue` inside the body must jump to the counter increment, not to the
            // top of the body — otherwise the counter never advances and we infinite-loop.
            size_t incrementStart = ctx.program.getCurrentOffset();
            for (size_t continueJump : ctx.loopManager.getContinueJumps()) {
                ctx.program.patchJump(continueJump, static_cast<uint64_t>(incrementStart));
            }

            // Increment counter
            ctx.emitter.emitWithLocation(bytecode::OpCode::LOAD_LOCAL, static_cast<uint64_t>(counterSlot), node);
            ctx.emitter.emitWithLocation(bytecode::OpCode::PUSH_INT,
                           static_cast<uint64_t>(ctx.program.getConstantPool().addInteger(1)), node);
            ctx.emitter.emitWithLocation(bytecode::OpCode::ADD, node);
            ctx.emitter.emitWithLocation(bytecode::OpCode::STORE_LOCAL, static_cast<uint64_t>(counterSlot), node);
            ctx.emitter.emitWithLocation(bytecode::OpCode::POP, node);

            // Jump back to loop start
            ctx.emitter.emitLoop(loopStart);

            ctx.emitter.emitWithLocation(bytecode::OpCode::LOOP_END, node);

            // Patch exit jump (target for the loop-condition exit)
            ctx.emitter.patchJump(exitJump);

            // `break` jumps land here — past the loop entirely.
            for (size_t breakJump : ctx.loopManager.getBreakJumps()) {
                ctx.emitter.patchJump(breakJump);
            }

            ctx.loopManager.exitLoop();
        }
        else if (isArrayListType) {
            // === ARRAYLIST FAST PATH ===
            // ArrayList.iterator() snapshots (data, count) into ListIterator.
            // Lower the foreach to that same shape directly: one count/data
            // snapshot followed by indexed array reads. An object whose class
            // overrides iterator() is asked for its iterator instead: its
            // length is 0, and the counter test then falls to emitIteratorStep.
            ctx.variableTracker.declareLocal("__foreach_arraylist__", value::ValueType::OBJECT, collectionClassNameForFastPath);
            ctx.functionFrameManager.updateMaxLocalSlot(ctx.variableTracker.getNextLocalSlot());
            size_t listSlot = lastDeclaredSlot(ctx);
            ctx.emitter.emitWithLocation(bytecode::OpCode::STORE_LOCAL, static_cast<uint64_t>(listSlot), node);
            ctx.emitter.emitWithLocation(bytecode::OpCode::POP, node);

            ctx.emitter.emitWithLocation(bytecode::OpCode::LOAD_LOCAL, static_cast<uint64_t>(listSlot), node);
            FieldAccessEmitter(ctx).emit(bytecode::OpCode::INLINE_GET_FIELD, stdlib::arrayList::DATA,
                                         collectionClassNameForFastPath, node);
            ctx.program.setLastInstructionFlags(bytecode::BytecodeProgram::INSTR_FLAG_LOOP_SOURCE);

            ctx.variableTracker.declareLocal("__foreach_arraylist_data__", value::ValueType::ARRAY, "");
            ctx.functionFrameManager.updateMaxLocalSlot(ctx.variableTracker.getNextLocalSlot());
            size_t dataSlot = lastDeclaredSlot(ctx);
            ctx.emitter.emitWithLocation(bytecode::OpCode::STORE_LOCAL, static_cast<uint64_t>(dataSlot), node);
            ctx.emitter.emitWithLocation(bytecode::OpCode::POP, node);

            ctx.emitter.emitWithLocation(bytecode::OpCode::LOAD_LOCAL, static_cast<uint64_t>(listSlot), node);
            FieldAccessEmitter(ctx).emit(bytecode::OpCode::INLINE_GET_FIELD, stdlib::arrayList::COUNT,
                                         collectionClassNameForFastPath, node);

            ctx.variableTracker.declareLocal("__foreach_length__", value::ValueType::INT, "");
            ctx.functionFrameManager.updateMaxLocalSlot(ctx.variableTracker.getNextLocalSlot());
            size_t lengthSlot = lastDeclaredSlot(ctx);
            ctx.emitter.emitWithLocation(bytecode::OpCode::STORE_LOCAL, static_cast<uint64_t>(lengthSlot), node);
            ctx.emitter.emitWithLocation(bytecode::OpCode::POP, node);

            const size_t iteratorSlot = emitOverriddenIterator(ctx, listSlot, lengthSlot, node);

            ctx.emitter.emitWithLocation(bytecode::OpCode::PUSH_INT,
                           static_cast<uint64_t>(ctx.program.getConstantPool().addInteger(0)), node);
            ctx.variableTracker.declareLocal("__foreach_counter__", value::ValueType::INT, "");
            ctx.functionFrameManager.updateMaxLocalSlot(ctx.variableTracker.getNextLocalSlot());
            size_t counterSlot = lastDeclaredSlot(ctx);
            ctx.emitter.emitWithLocation(bytecode::OpCode::STORE_LOCAL, static_cast<uint64_t>(counterSlot), node);
            ctx.emitter.emitWithLocation(bytecode::OpCode::POP, node);

            ctx.emitter.emitWithLocation(bytecode::OpCode::LOOP_START, node);

            size_t loopStart = ctx.program.getCurrentOffset();
            ctx.emitter.emitWithLocation(bytecode::OpCode::LOAD_LOCAL, static_cast<uint64_t>(counterSlot), node);
            ctx.emitter.emitWithLocation(bytecode::OpCode::LOAD_LOCAL, static_cast<uint64_t>(lengthSlot), node);
            ctx.emitter.emitWithLocation(bytecode::OpCode::GE, node);

            size_t indexedJump = ctx.emitter.emitJump(bytecode::OpCode::JUMP_IF_FALSE);

            ctx.variableTracker.declareLocal(varName, varType, varClassName, varNullable);
            ctx.functionFrameManager.updateMaxLocalSlot(ctx.variableTracker.getNextLocalSlot());
            size_t loopVarSlot = lastDeclaredSlot(ctx);

            const IteratorStep step = emitIteratorStep(ctx, iteratorSlot, loopVarSlot, node);
            ctx.emitter.patchJump(indexedJump);

            ctx.emitter.emitWithLocation(bytecode::OpCode::LOAD_LOCAL, static_cast<uint64_t>(dataSlot), node);
            ctx.emitter.emitWithLocation(bytecode::OpCode::LOAD_LOCAL, static_cast<uint64_t>(counterSlot), node);
            ctx.emitter.emitWithLocation(bytecode::OpCode::ARRAY_GET, node);

            ctx.emitter.emitWithLocation(bytecode::OpCode::STORE_LOCAL, static_cast<uint64_t>(loopVarSlot), node);
            ctx.emitter.emitWithLocation(bytecode::OpCode::POP, node);
            ctx.emitter.patchJump(step.bodyJump);

            size_t continueTarget = ctx.program.getCurrentOffset();
            ctx.loopManager.enterLoop(loopStart, continueTarget);

            if (node->getBody()) {
                statementCleanup::compileStatement(ctx, node->getBody());
            }

            size_t incrementStart = ctx.program.getCurrentOffset();
            for (size_t continueJump : ctx.loopManager.getContinueJumps()) {
                ctx.program.patchJump(continueJump, static_cast<uint64_t>(incrementStart));
            }

            ctx.emitter.emitWithLocation(bytecode::OpCode::LOAD_LOCAL, static_cast<uint64_t>(counterSlot), node);
            ctx.emitter.emitWithLocation(bytecode::OpCode::PUSH_INT,
                           static_cast<uint64_t>(ctx.program.getConstantPool().addInteger(1)), node);
            ctx.emitter.emitWithLocation(bytecode::OpCode::ADD, node);
            ctx.emitter.emitWithLocation(bytecode::OpCode::STORE_LOCAL, static_cast<uint64_t>(counterSlot), node);
            ctx.emitter.emitWithLocation(bytecode::OpCode::POP, node);

            ctx.emitter.emitLoop(loopStart);

            ctx.emitter.emitWithLocation(bytecode::OpCode::LOOP_END, node);

            ctx.emitter.patchJump(step.atEnd);

            for (size_t breakJump : ctx.loopManager.getBreakJumps()) {
                ctx.emitter.patchJump(breakJump);
            }

            ctx.emitter.emitWithLocation(bytecode::OpCode::LOAD_LOCAL, static_cast<uint64_t>(iteratorSlot), node);
            ctx.emitter.emitWithLocation(bytecode::OpCode::ITERATOR_CLOSE, node);
            ctx.emitter.emitWithLocation(bytecode::OpCode::POP, node);
            ctx.emitter.patchJump(step.noIterator);

            ctx.loopManager.exitLoop();
        }
        else {
            // === ITERATOR PATH ===
            // Use GET_ITERATOR, ITERATOR_HAS_NEXT, ITERATOR_NEXT opcodes.
            // Collection is already on the stack from node->getCollection()->accept().
            ctx.emitter.emitWithLocation(bytecode::OpCode::GET_ITERATOR, node);

            // Determine if collection is a known non-nullable variable
            bool iteratorNonNull = false;
            if (auto* collectionVar = dynamic_cast<ast::VariableNode*>(node->getCollection()))
            {
                const std::string& collVarName = collectionVar->getName();
                if (ctx.nullNarrowing.isNarrowedNonNull(collVarName))
                {
                    iteratorNonNull = true;
                }
                else if (ctx.variableTracker.existsInFunction(collVarName))
                {
                    iteratorNonNull = !ctx.variableTracker.getLocalNullableByName(collVarName);
                }
                else if (ctx.globalRegistry.exists(collVarName))
                {
                    iteratorNonNull = !ctx.globalRegistry.isNullable(collVarName);
                }
                if (iteratorNonNull)
                {
                    ctx.program.setLastInstructionFlags(bytecode::BytecodeProgram::INSTR_FLAG_NONNULL_RECEIVER);
                }
            }

            // Store iterator in local variable (STORE_LOCAL re-pushes — POP it)
            ctx.variableTracker.declareLocal("__foreach_iterator__", value::ValueType::OBJECT, "");
            ctx.functionFrameManager.updateMaxLocalSlot(ctx.variableTracker.getNextLocalSlot());
            size_t iteratorSlot = lastDeclaredSlot(ctx);
            ctx.emitter.emitWithLocation(bytecode::OpCode::STORE_LOCAL, static_cast<uint64_t>(iteratorSlot), node);
            ctx.emitter.emitWithLocation(bytecode::OpCode::POP, node);

            ctx.emitter.emitWithLocation(bytecode::OpCode::LOOP_START, node);

            // Loop start - check hasNext()
            size_t loopStart = ctx.program.getCurrentOffset();
            ctx.emitter.emitWithLocation(bytecode::OpCode::LOAD_LOCAL, static_cast<uint64_t>(iteratorSlot), node);
            ctx.emitter.emitWithLocation(bytecode::OpCode::ITERATOR_HAS_NEXT, node);
            if (iteratorNonNull)
            {
                ctx.program.setLastInstructionFlags(bytecode::BytecodeProgram::INSTR_FLAG_NONNULL_RECEIVER);
            }

            // Jump if false (no more elements)
            size_t exitJump = ctx.emitter.emitJump(bytecode::OpCode::JUMP_IF_FALSE);

            // Get next element
            ctx.emitter.emitWithLocation(bytecode::OpCode::LOAD_LOCAL, static_cast<uint64_t>(iteratorSlot), node);
            ctx.emitter.emitWithLocation(bytecode::OpCode::ITERATOR_NEXT, node);
            if (iteratorNonNull)
            {
                ctx.program.setLastInstructionFlags(bytecode::BytecodeProgram::INSTR_FLAG_NONNULL_RECEIVER);
            }

            // Store in loop variable (per-iter — needs POP for STORE_LOCAL re-push)
            ctx.variableTracker.declareLocal(varName, varType, varClassName, varNullable);
            ctx.functionFrameManager.updateMaxLocalSlot(ctx.variableTracker.getNextLocalSlot());
            size_t loopVarSlot = lastDeclaredSlot(ctx);
            ctx.emitter.emitWithLocation(bytecode::OpCode::STORE_LOCAL, static_cast<uint64_t>(loopVarSlot), node);
            ctx.emitter.emitWithLocation(bytecode::OpCode::POP, node);

            // Enter loop context
            size_t continueTarget = ctx.program.getCurrentOffset();
            ctx.loopManager.enterLoop(loopStart, continueTarget);

            // Compile body
            // MYT-271: braceless foreach-bodies need the same cleanup as braced.
            if (node->getBody()) {
                statementCleanup::compileStatement(ctx, node->getBody());
            }

            // `continue` inside the body re-runs the hasNext check at loopStart.
            for (size_t continueJump : ctx.loopManager.getContinueJumps()) {
                ctx.program.patchJump(continueJump, static_cast<uint64_t>(loopStart));
            }

            // Jump back to loop start (hasNext check)
            ctx.emitter.emitLoop(loopStart);

            ctx.emitter.emitWithLocation(bytecode::OpCode::LOOP_END, node);

            // Patch exit jump
            ctx.emitter.patchJump(exitJump);

            // `break` lands here so it still falls through to ITERATOR_CLOSE — otherwise
            // the iterator's resources leak when a loop is exited via break.
            for (size_t breakJump : ctx.loopManager.getBreakJumps()) {
                ctx.emitter.patchJump(breakJump);
            }

            // Cleanup: Close the iterator
            ctx.emitter.emitWithLocation(bytecode::OpCode::LOAD_LOCAL, static_cast<uint64_t>(iteratorSlot), node);
            ctx.emitter.emitWithLocation(bytecode::OpCode::ITERATOR_CLOSE, node);
            ctx.emitter.emitWithLocation(bytecode::OpCode::POP, node);

            ctx.loopManager.exitLoop();
        }

        ctx.variableTracker.endScope();

        return std::monostate{};
    }
}
