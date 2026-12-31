#include "BytecodeCompiler.hpp"
#include <cstddef>
#include "../../ast/nodes/annotations/AnnotationDeclarationNode.hpp"
#include "../../ast/utils/ImportClosure.hpp"
#include "../../optimizer/passes/annotation_folding/AnnotationConstantResolver.hpp"
#include "../../environment/registry/builtin/BuiltinSignatures.hpp"
#include "../../constants/CallConstants.hpp"
#include "../../types/RecordedType.hpp"
#include "../../types/TypeConversionUtils.hpp"
#include "../../types/TypeConversionBridge.hpp"
#include "analysis/LibraryNativeCalls.hpp"
#include "analysis/NestedReferenceCollector.hpp"
#include "registration/InterfaceMetadataBuilder.hpp"
#include "validation/DefiniteAssignmentPass.hpp"
#include "validation/TypeUseBoundsPass.hpp"
#include "visitors/GenericScopeHelper.hpp"
#include <algorithm>
#include <stdexcept>
#include <string_view>

namespace
{
    using FunctionMetadata = vm::bytecode::BytecodeProgram::FunctionMetadata;

    void applyBuiltinNativeMetadata(const std::string& name, FunctionMetadata& metadata)
    {
        const auto* builtin = environment::registry::builtin::findBuiltinSignature(name);
        if (!builtin)
        {
            return;
        }
        metadata.returnType = std::string(builtin->returnType);
        // `print` takes any number of values.
        metadata.parameterCount = name == "print" ? 0 : builtin->params.size();
        metadata.genericTypeParameters = builtin->typeParameters;
        metadata.genericTypeParameterBounds.resize(builtin->typeParameters.size());
        // A parameter of any type has no name a script could write: the native
        // takes the argument as it is.
        const auto& params = builtin->params;
        if (std::any_of(params.begin(), params.end(), [](const auto& param) { return param.first == "any"; }))
        {
            return;
        }
        for (const auto& [type, paramName] : params)
        {
            metadata.parameterTypes.push_back(type);
            metadata.parameterNames.push_back(paramName);
            metadata.parameterNullable.push_back(false);
        }
    }

    // The metadata of the native `builtinName`, called as `name`.
    FunctionMetadata nativeMetadata(const std::string& name, const std::string& builtinName)
    {
        FunctionMetadata metadata;
        metadata.name = name;
        metadata.isNative = true;
        metadata.parameterCount = 0;
        metadata.startOffset = 0;
        // A native owns no instructions. Left unset this was heap garbage,
        // which made offset-range scans over getFunctions() (peephole
        // jump threading) "find" natives at random.
        metadata.instructionCount = 0;
        metadata.localCount = 0;
        metadata.returnType = "";
        applyBuiltinNativeMetadata(builtinName, metadata);
        return metadata;
    }
}

namespace vm::compiler
{
    BytecodeCompiler::BytecodeCompiler(std::shared_ptr<environment::Environment> env,
                                       bool skipStrictValidation)
        : environment(env)
        , emitter(program)
        , typeInference(program, env, variableTracker, globalRegistry)
        , typeValidator(env)
        , interfaceRegistrar(env, typeSubstitutionService, typeDeclarations)
        , classRegistrar(env, program, typeDeclarations, &interfaceRegistrar)
        , functionRegistrar(env, program)
        , compileTimeValidator(std::make_unique<validation::CompileTimeValidator>(env, program))
        , fieldInitValidator(std::make_unique<validation::FieldInitializationValidator>(env))
        , context(*this, program, env, emitter, variableTracker, globalRegistry,
                  functionFrameManager, loopManager, switchManager, exceptionManager,
                  typeInference, typeValidator, typeSubstitutionService)
        , literalCompiler(context)
        , arrayCompiler(context)
        , expressionCompiler(context, literalCompiler, arrayCompiler)
        , statementCompiler(context)
        , controlFlowCompiler(context)
        , functionCompiler(context)
        , classCompiler(context)
        , skipStrictValidation(skipStrictValidation)
    {
        typeInference.setTypeValidator(&typeValidator);
        typeInference.setResolvedTypes(&context.resolvedTypes);
        typeInference.setNullNarrowingTracker(&context.nullNarrowing);
        // MYT-608: a bare field name and `this.f` are one null-fact key.
        context.nullNarrowing.setKeyResolver([&inference = typeInference](const std::string& key) {
            return inference.canonicalNullKey(key);
        });
        // MYT-612: a name is a global where no local of that name is visible.
        context.nullNarrowing.setGlobalPredicate([this](const std::string& name) {
            const size_t start = context.functionFrameManager.isInFunction()
                ? context.functionFrameManager.currentFrame().localStartSlot : 0;
            return context.variableTracker.resolveLocal(name, start) == SIZE_MAX &&
                   context.globalRegistry.exists(name);
        });
        typeInference.setTypeParameterBounds(
            [this](const std::string& name) -> std::optional<std::vector<std::string>> {
                if (!visitors::isTypeParamInScope(context, name)) return std::nullopt;
                return visitors::typeParamBoundsInScope(context, name);
            });
        typeInference.setTypeParameterMayBeNull([this](const std::string& name) {
            return visitors::typeParamInScopeMayBeNullable(context, name);
        });
        // MYT-600, MYT-752: a type parameter in scope (class, method, function),
        // whatever its spelling, is a type of its own.
        typeValidator.setTypeParameterOracle([this](const std::string& name) {
            return visitors::isTypeParamInScope(context, name);
        });
        typeValidator.setTypeParameterBounds([this](const std::string& name) {
            return visitors::typeParamConstraintsInScope(context, name);
        });
        typeValidator.setTypeParameterOwner([this](const std::string& name) {
            return visitors::typeParamOwnerInScope(context, name);
        });

        context.compileTimeValidator = compileTimeValidator.get();
        classRegistrar.setCompileTimeValidator(compileTimeValidator.get());

        // MYT-35 follow-up — give the registrar a back-pointer so analyzer
        // checks (MYT-50 missing-@Override, etc.) can push warnings into
        // this compiler's sink. Picked up by the CLI driver after compile().
        classRegistrar.setBytecodeCompiler(this);
    }

    bytecode::BytecodeProgram BytecodeCompiler::compile(ast::ASTNode* root)
    {
        if (!root) {
            throw std::runtime_error("Cannot compile null AST root");
        }

        // The AST compiled before is freed: nothing may still name its nodes.
        typeDeclarations.forgetNodes();
        classRegistrar.beginProgram();
        context.resolvedTypes.clear();
        typeInference.forgetKeptNullness();

        program.setSourceFilePath(root->getLocation().getFilename());

        // First, register all native functions from the environment
        for (const auto& name : environment->getNativeRegistry()->getAllNativeFunctionNames()) {
            program.registerFunction(name, nativeMetadata(name, name));
        }
        const std::string_view prefix = constants::call::BUILTIN_PREFIX;
        for (const auto& name : analysis::LibraryNativeCalls::keep(root, *environment)) {
            program.registerFunction(name, nativeMetadata(name, name.substr(prefix.size())));
        }

        // Second, pre-register all function signatures (allows forward references and mutual recursion)
        functionRegistrar.registerFunctionSignatures(root);

        // MYT-108: pre-register annotation type declarations so usage validation
        // (which runs inside class registration) can resolve user-defined annotations.
        preRegisterAnnotationDeclarations(root);

        // MYT-376: fold constant-expression / `Class::FIELD` annotation
        // arguments to literal TypedAnnotationValues BEFORE class registration
        // serializes annotation metadata. Imports are already resolved
        // (ScriptInterpreter::resolveImports runs before compile), so the
        // resolver also folds annotations in imported files and can resolve
        // constants declared across file boundaries.
        optimizer::passes::annotation_folding::AnnotationConstantResolver::resolve(root);

        // Third, register all classes and interfaces using registrars
        registerClassesForBytecode(root);
        classRegistrar.reportLibraryCodeDifferences();

        // Fourth, establish parent-child relationships
        linkParentClasses(root);

        // MYT-731: bounds need every class and its parents, imported ones too.
        validation::TypeUseBoundsPass::requireBounds(*environment, root);

        // MYT-735: `A a;` holds null until it is assigned.
        validation::DefiniteAssignmentPass::requireAssigned(root);

        // Fifth, validate field initialization dependencies (detect circular references)
        fieldInitValidator->validateFieldInitializations(root);

        // Sixth, validate @Throw annotations now that all classes are registered
        functionRegistrar.validateThrowAnnotations(root);
        interfaceRegistrar.validateThrowAnnotations(root);  // MYT-651

        // Create implicit "main" function frame for global scope so global-scope
        // variables can be tracked and captured by lambdas.
        context.functionFrameManager.enterFunctionFrame("",
                                                        "void",
                                                        context.variableTracker.getNextLocalSlot(),
                                                        context.variableTracker.getCurrentScopeDepth(),
                                                        false,
                                                        false);
        context.variableTracker.beginScope();
        context.variableTracker.beginScope();

        // Top-level decl promotion: build the set of identifier names referenced
        // from any nested non-lambda function/method body BEFORE visiting top-level
        // statements, so emitVariableDeclaration can decide global-vs-local at the
        // point of emission. Lambdas are excluded — captureScopeVariables handles
        // them via the existing capture path. Imports stay globals (handled by
        // inImportedFile).
        {
            auto refs = analysis::NestedReferenceCollector::collect(root);
            context.nestedReferencesPessimistic = refs.pessimistic;
            context.namesReferencedByNestedNonLambdaFns = std::move(refs.names);
        }

        // Visit the root node to generate bytecode
        {
            // MYT-611: top-level lambdas are analysed against the program.
            visitors::EnclosingBodyScope topLevelBody(context, root, /*programLevel=*/true);
            root->accept(*this);
        }

        // Publish the top-level local count before tearing the frame down —
        // OSR needs this to tier-up loops at script scope (the top-level
        // isn't registered as a FunctionMetadata).
        const size_t topLevelLocalCount = context.functionFrameManager.getLocalCount();
        program.setTopLevelLocalCount(topLevelLocalCount);

        std::vector<std::string> topLevelLocalNames = program.getTopLevelLocalNames();
        if (topLevelLocalNames.size() < topLevelLocalCount) {
            topLevelLocalNames.resize(topLevelLocalCount);
        }
        for (const auto& local : context.variableTracker.getLocals()) {
            if (local.slot < topLevelLocalNames.size()) {
                topLevelLocalNames[local.slot] = local.name;
            }
        }
        program.setTopLevelLocalNames(topLevelLocalNames);

        // Exit the implicit main function frame
        context.variableTracker.endScope();
        context.variableTracker.endScope();
        context.functionFrameManager.exitFunctionFrame();

        // Validate all class methods have bytecode implementations.
        // Skip in Release mode since the AST optimizer may have removed unused methods.
        if (!skipStrictValidation) {
            classRegistrar.validateAllClassesHaveBytecode(root);
        }

        // Emit halt instruction
        context.emitter.emitWithLocation(bytecode::OpCode::HALT, root);

        // Bytecode-level post-processing — runs the LoopOptimization, Peephole,
        // TrivialSetterInlining, TrivialGetterInlining, and LocalArrayFusion
        // passes in registration order. See mType/vm/optimization/ for the pipeline.
        bytecodeOptimizationService.optimize(program);

        // MYT-318: validate operand-count contract before execution so the
        // hot-path executors covered by the validator's table can drop their
        // runtime defensive checks. Runs after every transformation pass.
        program.validateInstructionOperands();

        return std::move(program);
    }

    void BytecodeCompiler::preRegisterAnnotationDeclarations(ast::ASTNode* node)
    {
        // The annotation keyword is only legal at top level.
        ast::utils::forEachStatementInClosure(node, [this](ast::ASTNode* statement) {
            if (auto* declaration = dynamic_cast<ast::AnnotationDeclarationNode*>(statement))
            {
                visitAnnotationDeclarationNode(declaration);
            }
        });
    }

    void BytecodeCompiler::registerClassesForBytecode(ast::ASTNode* node)
    {
        // Register interfaces FIRST so classes can validate against them
        interfaceRegistrar.registerInterfaces(node);

        classRegistrar.registerClasses(node);

        // Extract interface metadata for bytecode serialization
        extractInterfaceMetadata(node);
    }

    void BytecodeCompiler::extractInterfaceMetadata(ast::ASTNode* node)
    {
        ast::utils::forEachStatementInClosure(node, [this](ast::ASTNode* statement) {
            const auto* interfaceNode = dynamic_cast<const ast::nodes::classes::InterfaceNode*>(statement);
            if (interfaceNode)
            {
                program.addInterface(registration::interfaceMetadata(*interfaceNode, environment));
            }
        });
    }

    void BytecodeCompiler::linkParentClasses(ast::ASTNode* node)
    {
        classRegistrar.linkParentClasses(node);
        // MYT-594/595/732: the override and implements checks need every parent link and its
        // type substitutions in place, including for imported classes.
        classRegistrar.validateInheritedContracts(node);
    }
}
