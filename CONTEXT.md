# mType Domain Context

Domain vocabulary used by the `/improve-codebase-architecture` skill and other planning workflows. Keep entries short and load-bearing — this file is for shared language, not user docs.

## Parsing

- **Parser** — deep module that turns a token stream into an AST. Single class `parser::Parser`, implementation split across `Parser_*.cpp` partials (Core/Class/Statement/Expression) for compile-time parallelism. External callers see only `parseProgram()` and `getImportManager()`. Internal layering is by grammar region, not file boundaries.
- **Token** — lexer output unit (`token::Token`). Consumed via `parser::TokenStream`, the cursor abstraction with `current()`, `advance()`, `peekAhead()`, `expect()`.
- **AST** — the `ast::ASTNode` hierarchy. Parser produces; optimizer rewrites; BytecodeCompiler consumes. Nodes are grouped under `ast/nodes/{classes,expressions,functions,statements}/`.
- **GenericType** — recursive type descriptor (`ast::GenericType`). Built by `parser::TypeParser` directly from the token stream (no callbacks into Parser).
- **ParserContextState** — parser-private state (`insideClass`, `awaitPlace`, `insideFunction`, `insideInterface`, `insideConstructor`, `recursionDepth`) with RAII guards. `awaitPlace` is the kind of code around the cursor: whether `await` may stand there, and what the error says when not. Lives as a member of `Parser`.
- **TypeParser** — free-standing parser for `GenericType` syntax. Kept separate from `Parser` because it has multiple callers (ParameterParser, MethodParser, FieldParser) and no recursive callback to expression parsing.
- **StatementTypeDetector** — lookahead dispatch table mapping a token window to a `StatementType` enum. Used by `Parser` to choose which body to invoke per statement.
- **TypeRegistry (parser-local)** — tracks declared class/interface/function names *during parsing* for duplicate-declaration diagnostics. Parser-private, unrelated to the runtime type catalog.

## Compilation pipeline

- **Bytecode** — `vm::bytecode::BytecodeProgram` is the post-compile artifact (`.mtc` files). Holds an `Instruction` stream + constant pool + class metadata.
- **BytecodeCompiler** — walks AST and emits `Instruction`s. Implementation fragmented across `vm/compiler/visitors/` and `vm/compiler/registration/` — that fragmentation is internal seams behind a small `compile(root) → BytecodeProgram` interface, not interface leakage.
- **OptimizationService** — owns AST optimization passes (member synthesis, constant folding, escape analysis). Code that never runs is not their work: the compiler checks it and leaves it out of the bytecode (`vm/compiler/visitors/UnreachableCode`). Runs between Parser and BytecodeCompiler when `-release` is set.
- **BytecodeOptimizationService** — owns post-AST bytecode passes (LoopOptimization, Peephole, TrivialSetterInlining, TrivialGetterInlining, LocalArrayFusion). Runs at the end of `BytecodeCompiler::compile()`, mutating the `BytecodeProgram` in place. Mirrors `OptimizationService`'s structure: each pass extends `vm::optimization::base::BytecodePass`, registration order is fixed, gating via `BytecodeOptimizationConfig` flags. Passes are individually testable against a hand-crafted `BytecodeProgram` (no source compile needed).

## Runtime

- **VirtualMachine** — stack-based execution engine. Holds the call stack and dispatches instructions to category-specific **Executors**.
- **Executor** — handler for one category of opcodes (`ArithmeticExecutor`, `ControlFlowExecutor`, `FunctionExecutor`, …). Receive an `ExecutionContext` reference.
- **ExecutionContext** — narrow holder of frame-local mutable state (program, IP, callStack, stackManager, stats, debug source-loc, pendingTypeArgs). Cross-cutting state (Environment, VM back-pointer, loaded-programs catalog) is no longer threaded through this type — vm-coupled executors take those as constructor params. Frame-local executors (Stack/Arithmetic/Bitwise/Logical/Comparison/Lambda/Exception-marker handlers) consume only ExecutionContext, making them test-isolatable without a VirtualMachine.
- **Environment** — owns runtime registries: `TypeCatalog` (also accessible as `ClassRegistry` via inheritance — see Types section), `FunctionRegistry`, `VariableManager`, `ScopeManager`, `NativeRegistry`. The seam between scoping (`manager/`) and symbol tables (`registry/`) is currently muddy.
- **Value** — tagged union (`value::Value`) carrying a `ValueType` tag and a payload. Primitives, references to heap objects, arrays, lambdas, strings (interned via `StringPool`).

## Types

- A type in mType has two representations, with one runtime catalog owning the live metadata:
  - **GenericType (AST)** — parse-time descriptor with raw type strings.
  - **ClassDefinition** (and its sibling `MethodDefinition`, `FieldDefinition`, `ConstructorDefinition`, `InterfaceDefinition`, `AnnotationDefinition`, `FunctionDefinition`, `VariableDefinition`) — runtime metadata, each owning its own `std::string name` field. There is no shared base class; each definition is concrete. Lifecycle is owned by the catalog.
- **TypeCatalog** (`environment/registry/`) is the single runtime home for everything the compiler and VM ask about a type: class lifecycle, inheritance graph, primitive / Box mapping, generic-parameter lists, collection/array metadata, subtype queries, and reified generic-instance interning. It inherits `ClassRegistry`, so legacy `env->getClassRegistry()->X()` call sites still resolve to TypeCatalog by Liskov substitution; new code uses `env->getTypeCatalog()`. The former `types::TypeRegistry` global singleton was absorbed; standalone helpers (`ExtendedTypeInfo`, `ArrayTypeParser`, `GenericInstantiationParser`, `InheritanceChainTraverser`) now live in `types/TypeDescriptors.hpp`.
- Definition headers live next to their registries in `environment/registry/`. The former `runtimeTypes/` directory was dissolved when the `runtimeTypes::Definition` base class (which contributed only `getName()`) was removed. `ObjectInstance` moved to `value/` since it's a runtime instance, not a definition. `ArrayOperationsNative` moved to `environment/registry/builtin/` alongside other builtin registrars. Namespace identifiers (`runtimeTypes::klass::X`, `runtimeTypes::global::X`) are preserved for now to limit the rename surface; a follow-up commit can align namespaces to the new folder.

## Plugins & native code

- **Plugin** — runtime-loaded shared library exposing the C ABI in `plugin/PluginHostApi.h`. Routed through `NativeDelegate`; unloading invalidates `BytecodeProgram::clearNativeCacheSlots()`.

## Architectural exceptions (line-count rule)

These files are deliberately allowed to exceed the 500-line `.cpp` cap because they are **deep modules** — large behaviour behind a small interface:

- `parser/Parser.hpp` (the class declaration, post-consolidation)
- `parser/TypeParser.cpp`
- `parser/utilities/StatementTypeDetector.cpp`

Each `Parser_*.cpp` partial still targets the 500-line guideline.
