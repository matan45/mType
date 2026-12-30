#pragma once
#include "../../bytecode/BytecodeProgram.hpp"
#include "../../../environment/Environment.hpp"
#include "../emission/BytecodeEmitter.hpp"
#include "../variables/VariableTracker.hpp"
#include "../variables/GlobalVariableRegistry.hpp"
#include "../variables/FunctionFrameManager.hpp"
#include "../control/LoopContextManager.hpp"
#include "../control/SwitchContextManager.hpp"
#include "../control/ExceptionContextManager.hpp"
#include "../types/TypeInferenceEngine.hpp"
#include "../types/TypeValidator.hpp"
#include "../../../types/TypeSubstitutionService.hpp"
#include "../types/ExpectedTypeContext.hpp"
#include "../types/NullNarrowingTracker.hpp"
#include "../analysis/ClosureAssignmentScan.hpp"
#include "../analysis/NestedReferenceCollector.hpp"
#include "../../../ast/nodes/classes/ClassNode.hpp"
#include "../../../ast/ASTVisitor.hpp"
#include "../../../value/ValueType.hpp"
#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <unordered_set>
#include <string>
#include <utility>

namespace vm::compiler
{
    class BytecodeCompiler;  // Forward declaration

    // Compile-time gate for per-scope STACK_SCOPE_ENTER / STACK_SCOPE_LEAVE
    // emission around blocks containing NEW_STACK allocations. Flip to false
    // to validate that the new opcodes are inert (no .mtc format change risk
    // — the compiler simply stops emitting them). Independent of the
    // runtime `--no-stack-scope-release` flag, which forces the interpreter
    // and JIT to treat already-emitted opcodes as no-ops.
    inline constexpr bool kEmitStackScopeOps = true;

    // Runtime cap on CallFrame::stackObjectScopeStack. MUST match
    // CallFrame::kStackObjectScopeStackCap in vm/runtime/context/
    // ExecutionContext.hpp — the compiler suppresses ENTER/LEAVE emission
    // once the live compile-time scope depth would push past this cap,
    // where the runtime releases nothing at a LEAVE. Mirrored as a
    // compiler-local constant to avoid dragging the runtime header into
    // every compiler TU.
    inline constexpr uint32_t kCompilerStackObjectScopeStackCap = 8;
}

namespace vm::compiler::validation
{
    class CompileTimeValidator;  // Forward declaration
}

namespace vm::compiler::visitors
{
    class CompoundRead;  // Forward declaration

    // How a call on a value object gets its receiver, instead of evaluating
    // the receiver expression (ValueFieldWriteBack::emitCall).
    struct CallReceiver
    {
        const ast::ASTNode* call;
        std::function<void()> emit;
        size_t depth;         // how many values `emit` pushes, the receiver last
        bool afterArguments;  // the arguments may change it: they are evaluated first
    };

    /**
     * Shared context for all visitor compilers
     * Provides access to all compiler components and state
     */
    struct CompilerContext
    {
        // Visitor for delegation
        ast::ASTVisitor<value::Value>& visitor;
        // Core components
        bytecode::BytecodeProgram& program;
        std::shared_ptr<environment::Environment> env;

        // Helper components
        emission::BytecodeEmitter& emitter;
        variables::VariableTracker& variableTracker;
        variables::GlobalVariableRegistry& globalRegistry;
        variables::FunctionFrameManager& functionFrameManager;
        control::LoopContextManager& loopManager;
        control::SwitchContextManager& switchManager;
        control::ExceptionContextManager& exceptionManager;
        types::TypeInferenceEngine& typeInference;
        types::TypeValidator& typeValidator;
        ::types::TypeSubstitutionService& typeSubstitutionService;
        validation::CompileTimeValidator* compileTimeValidator = nullptr;

        // Class context (for member access)
        ast::ClassNode* currentClassNode = nullptr;
        // Function/method body context — needed so visitors can see method-
        // level / function-level generic type parameters. MYT-218: without
        // this, `obj isClassOf T` where T is a free generic function's type
        // param fell through to plain INSTANCEOF and silently returned false
        // at runtime.
        ast::MethodNode* currentMethodNode = nullptr;
        ast::FunctionNode* currentFunctionNode = nullptr;
        // MYT-611: the body being compiled (a function, method or constructor
        // body, or the program for top-level code): what a lambda written in
        // it is analysed against (analysis::LambdaCaptureStability). Set with
        // EnclosingBodyScope.
        ast::ASTNode* enclosingBodyRoot = nullptr;
        // The names that lambdas and other callables anywhere in that body use,
        // once something asked for them.
        std::optional<analysis::NestedReferenceResult> namesInNestedCallables;
        // MYT-612: the statement being compiled as a statement (its value is
        // unused), set by statementCleanup::compileStatement.
        ast::ASTNode* currentStatement = nullptr;
        // Set for the next compileInstanceMethodCall (ValueFieldWriteBack).
        const CallReceiver* callReceiver = nullptr;
        // The read half of the compound assignment being compiled, when its
        // target is evaluated already.
        CompoundRead* compoundRead = nullptr;
        bool inInstanceMethod = false;
        bool inStaticMethod = false;

        // Generic type binding stack for functions and methods
        std::vector<std::unordered_map<std::string, std::string>> genericTypeBindingStack;

        // Expected type context stack for bidirectional type checking
        std::vector<types::ExpectedTypeContext> expectedTypeContextStack;

        // Null narrowing tracker for smart casts
        types::NullNarrowingTracker nullNarrowing;

        // The types found while an expression was compiled, for what is
        // checked after it: the result of a generic function call ("Int"
        // instead of "T"; its bindings are popped by then), and what the
        // branches of a conditional expression left ("" when not known).
        std::unordered_map<const ast::ASTNode*, std::string> resolvedTypes;

        // MYT-XXX (top-level decl promotion): identifier names referenced from
        // any nested non-lambda function/method body in the program. A
        // top-level decl whose name is in this set must stay a global
        // (DECLARE_VAR) so the nested function's name-based Environment lookup
        // keeps working. Populated once at the start of BytecodeCompiler::
        // compile by NestedReferenceCollector. The companion flag
        // `nestedReferencesPessimistic` reports whether the collector bailed
        // out on an unknown AST node — when true, treat every name as
        // referenced and disable promotion.
        // Stored as plain fields (not the analyser's NestedReferenceResult
        // struct) so this header doesn't need to pull in
        // NestedReferenceCollector.hpp — that header would expose the
        // vm::compiler::analysis namespace and shadow the global ::analysis
        // namespace in any TU that includes us via BytecodeCompiler.hpp.
        std::unordered_set<std::string> namesReferencedByNestedNonLambdaFns;
        bool nestedReferencesPessimistic = false;

        // MYT-XXX: true while the visitor is descending into an imported
        // file's AST (set in visitImportNode around importedAST->accept).
        // Top-level decls from imported files always stay globals — other
        // modules may have imported their PUBLIC names, and we don't have
        // a cross-module slot-binding scheme.
        bool inImportedFile = false;

        CompilerContext(
            ast::ASTVisitor<value::Value>& vis,
            bytecode::BytecodeProgram& prog,
            std::shared_ptr<environment::Environment> env,
            emission::BytecodeEmitter& emit,
            variables::VariableTracker& varTracker,
            variables::GlobalVariableRegistry& globalReg,
            variables::FunctionFrameManager& funcFrameMgr,
            control::LoopContextManager& loopMgr,
            control::SwitchContextManager& switchMgr,
            control::ExceptionContextManager& excMgr,
            types::TypeInferenceEngine& typeInf,
            types::TypeValidator& typeVal,
            ::types::TypeSubstitutionService& typeSubstService
        )
            : visitor(vis)
            , program(prog)
            , env(env)
            , emitter(emit)
            , variableTracker(varTracker)
            , globalRegistry(globalReg)
            , functionFrameManager(funcFrameMgr)
            , loopManager(loopMgr)
            , switchManager(switchMgr)
            , exceptionManager(excMgr)
            , typeInference(typeInf)
            , typeValidator(typeVal)
            , typeSubstitutionService(typeSubstService)
        {
        }

        // Generic type binding management
        void pushGenericTypeBindings(const std::unordered_map<std::string, std::string>& bindings)
        {
            genericTypeBindingStack.push_back(bindings);
        }

        void popGenericTypeBindings()
        {
            if (!genericTypeBindingStack.empty())
            {
                genericTypeBindingStack.pop_back();
            }
        }

        std::unordered_map<std::string, std::string> getCurrentGenericTypeBindings() const
        {
            if (genericTypeBindingStack.empty())
            {
                return {};
            }
            return genericTypeBindingStack.back();
        }

        std::string resolveGenericType(const std::string& typeName) const
        {
            // Get the most recent generic type bindings
            if (genericTypeBindingStack.empty())
            {
                return typeName;  // No bindings available
            }

            // Use TypeSubstitutionService to handle nested generics (e.g., "TypeToken<T>" -> "TypeToken<Int>")
            return typeSubstitutionService.resolveGenericType(typeName, genericTypeBindingStack.back());
        }

        // Expected type context management for bidirectional type checking
        void pushExpectedTypeContext(const types::ExpectedTypeContext& context)
        {
            expectedTypeContextStack.push_back(context);
        }

        void popExpectedTypeContext()
        {
            if (!expectedTypeContextStack.empty())
            {
                expectedTypeContextStack.pop_back();
            }
        }

        types::ExpectedTypeContext getCurrentExpectedTypeContext() const
        {
            if (expectedTypeContextStack.empty())
            {
                return types::ExpectedTypeContext::none();
            }
            return expectedTypeContextStack.back();
        }

        bool hasExpectedTypeContext() const
        {
            return !expectedTypeContextStack.empty() &&
                   expectedTypeContextStack.back().isActive;
        }
    };

    // RAII guard for CompilerContext::inImportedFile. Saves and restores the
    // flag across an AST visit so an exception escaping the visit does not
    // leave the flag stuck in the wrong state. Mirrors the guard pattern in
    // parser/ParserContextState.hpp.
    class ImportedFileContextGuard
    {
    public:
        ImportedFileContextGuard(CompilerContext& ctx, bool value)
            : ctx_(ctx), saved_(ctx.inImportedFile)
        {
            ctx_.inImportedFile = value;
        }
        ~ImportedFileContextGuard() { ctx_.inImportedFile = saved_; }
        ImportedFileContextGuard(const ImportedFileContextGuard&) = delete;
        ImportedFileContextGuard& operator=(const ImportedFileContextGuard&) = delete;
        ImportedFileContextGuard(ImportedFileContextGuard&&) = delete;
        ImportedFileContextGuard& operator=(ImportedFileContextGuard&&) = delete;

    private:
        CompilerContext& ctx_;
        bool saved_;
    };

    // MYT-611: RAII guard for CompilerContext::enclosingBodyRoot, held while
    // a function, method or constructor body, or a file's top-level code,
    // compiles. MYT-612: it also tells null narrowing which variables the
    // body's nested callables assign (they never narrow in it); for a file's
    // top-level code (`programLevel`), those are also every global any
    // callable of the program assigns.
    class EnclosingBodyScope
    {
    public:
        EnclosingBodyScope(CompilerContext& ctx, ast::ASTNode* body, bool programLevel = false)
            : ctx_(ctx), saved_(ctx.enclosingBodyRoot), savedNames_(std::exchange(ctx.namesInNestedCallables, {})),
              savedAssigned_(assignedIn(ctx, body, programLevel))
        {
            ctx_.enclosingBodyRoot = body;
        }
        ~EnclosingBodyScope()
        {
            ctx_.enclosingBodyRoot = saved_;
            ctx_.namesInNestedCallables = std::move(savedNames_);
            ctx_.nullNarrowing.setClosureAssigned(std::move(savedAssigned_));
        }
        EnclosingBodyScope(const EnclosingBodyScope&) = delete;
        EnclosingBodyScope& operator=(const EnclosingBodyScope&) = delete;

    private:
        // Installs the body's set and returns the one it replaces.
        static types::NullNarrowingTracker::ClosureAssigned assignedIn(CompilerContext& ctx, ast::ASTNode* body,
                                                                       bool programLevel)
        {
            auto scan = analysis::ClosureAssignmentScan::storedByNestedCallables(body);
            types::NullNarrowingTracker::ClosureAssigned assigned{std::move(scan.names), scan.unknown};
            if (programLevel)
            {
                ctx.nullNarrowing.addProgramClosureAssigned(assigned);
            }
            return ctx.nullNarrowing.setClosureAssigned(std::move(assigned));
        }

        CompilerContext& ctx_;
        ast::ASTNode* saved_;
        std::optional<analysis::NestedReferenceResult> savedNames_;
        types::NullNarrowingTracker::ClosureAssigned savedAssigned_;
    };
}
