#include "SymbolRegistrationVisitor.hpp"
#include "../DocumentManager.hpp"
#include "../../../mType/ast/nodes/statements/ProgramNode.hpp"
#include "../../../mType/ast/nodes/classes/ClassNode.hpp"
#include "../../../mType/ast/nodes/classes/MethodNode.hpp"
#include "../../../mType/ast/nodes/classes/FieldNode.hpp"
#include "../../../mType/ast/nodes/classes/InterfaceNode.hpp"
#include "../../../mType/ast/nodes/classes/ConstructorNode.hpp"
#include "../../../mType/ast/nodes/functions/FunctionNode.hpp"
#include "../../../mType/ast/nodes/annotations/AnnotationDeclarationNode.hpp"
#include "../../../mType/environment/registry/AnnotationDefinitionFactory.hpp"
#include "../../../mType/environment/registry/AnnotationRegistry.hpp"
#include "../../../mType/environment/registry/ClassDefinition.hpp"
#include "../../../mType/environment/registry/MethodDefinition.hpp"
#include "../../../mType/environment/registry/FieldDefinition.hpp"
#include "../../../mType/environment/registry/ConstructorDefinition.hpp"
#include "../../../mType/environment/registry/InterfaceDefinition.hpp"
#include "../../../mType/environment/registry/FunctionDefinition.hpp"
#include "../../../mType/optimizer/passes/lombok/LombokPolicy.hpp"
#include "../../../mType/value/ValueType.hpp"
#include "../../../mType/types/UnifiedType.hpp"
#include "TypeNames.hpp"

namespace mtype::lsp {

namespace {

using DeclaredParams = std::vector<std::pair<std::string, std::shared_ptr<ast::GenericType>>>;
using ParamList = std::vector<std::pair<std::string, value::ParameterType>>;
using UnifiedParamList = std::vector<std::pair<std::string, types::UnifiedTypePtr>>;

// MYT-357 / MYT-496 — every registered type keeps its FULL declared spelling
// ("Box<Int>", "List<T[]>", "Foo[]", "Bar?"), not just the base name, so a
// member typed `List<T>` can substitute to `List<Int>` and array parameters
// stay arrays. Class methods, fields, interface signatures and free
// functions all go through analysis::TypeNames: the interface-conformance
// diagnostic (DocumentManager.cpp) compares the two sides by toString(), so
// they must be built the same way.
void declaredParams(const DeclaredParams& declared, ParamList& params, UnifiedParamList& unified) {
    for (const auto& [paramName, genericType] : declared) {
        params.emplace_back(paramName, analysis::parameterTypeOf(genericType.get()));
        unified.emplace_back(paramName, analysis::unifiedTypeOf(genericType.get()));
        params.back().second.nullable = unified.back().second && unified.back().second->isNullable();
    }
}

std::shared_ptr<runtimeTypes::klass::MethodDefinition> buildMethodDefinition(
    const ast::nodes::classes::MethodNode& node) {
    ParamList params;
    UnifiedParamList unifiedParams;
    declaredParams(node.getGenericParameters(), params, unifiedParams);
    auto method = std::make_shared<runtimeTypes::klass::MethodDefinition>(
        node.getName(),
        node.getReturnType(),
        params,
        node.getBody(),
        node.getIsStatic(),
        analysis::unifiedTypeOf(node.getGenericReturnType().get()),
        unifiedParams,
        // MYT-630: the implements-check matches them by position.
        node.getGenericTypeParameters(),
        std::unordered_map<std::string, std::string>{},
        node.getAccessModifier());
    // MYT-594 — the implements-check needs it: an inherited abstract method
    // does not implement an interface method for a concrete class.
    method->setAbstract(node.isAbstract());
    method->setIsAsync(node.getIsAsync());
    method->setGenerated(node.isGenerated());
    method->setSourceLocation(node.getLocation());
    for (const auto& annotation : node.getAnnotations()) method->addAnnotation(annotation);
    return method;
}

// The UnifiedType lets hover / ReceiverTypeResolver resolve the declared
// class of OBJECT-typed fields (`Class::field.method()`, MYT-357).
std::shared_ptr<runtimeTypes::klass::FieldDefinition> buildFieldDefinition(
    const ast::nodes::classes::FieldNode& node) {
    return std::make_shared<runtimeTypes::klass::FieldDefinition>(
        node.getName(),
        node.getType(),
        analysis::unifiedTypeOf(node.getGenericType().get()),
        value::Value{},  // Empty value for LSP (std::variant with monostate)
        node.getIsStatic(),
        node.getIsFinal(),
        node.getAccessModifier());
}

runtimeTypes::klass::MethodSignature buildSignature(const ast::nodes::functions::FunctionNode& node) {
    runtimeTypes::klass::MethodSignature signature;
    signature.name = node.getName();
    signature.returnType = analysis::unifiedTypeOf(node.getGenericReturnType().get());
    for (const auto& [paramName, paramGenericType] : node.getGenericParameters()) {
        signature.parameters.emplace_back(paramName, analysis::unifiedTypeOf(paramGenericType.get()));
    }
    signature.genericParameters = node.getGenericTypeParameters();
    signature.isAsync = node.getIsAsync();
    return signature;
}

}  // namespace

SymbolRegistrationVisitor::SymbolRegistrationVisitor(std::shared_ptr<environment::Environment> env)
    : environment_(env) {
}

std::unordered_map<std::string, SymbolLocationInfo> SymbolRegistrationVisitor::registerPrograms(
    const std::vector<std::unique_ptr<ast::ASTNode>>& programs,
    const std::string& uri,
    std::shared_ptr<environment::Environment> env) {
    SymbolRegistrationVisitor visitor(std::move(env));
    for (const auto& program : programs) {
        if (program) {
            visitor.processProgram(program.get(), uri);
        }
    }
    return visitor.symbolLocations_;
}

void SymbolRegistrationVisitor::processProgram(ast::ASTNode* programNode, const std::string& uri) {
    currentUri_ = uri;

    if (!programNode) return;

    // Try to cast to ProgramNode
    auto* progNode = dynamic_cast<ast::nodes::statements::ProgramNode*>(programNode);
    if (!progNode) return;

    // Process all statements in the program
    for (const auto& statement : progNode->getStatements()) {
        if (statement) {
            processStatement(statement.get());
        }
    }
}

void SymbolRegistrationVisitor::processStatement(ast::ASTNode* node) {
    if (!node) return;

    // Check if it's a class node
    if (auto* classNode = dynamic_cast<ast::nodes::classes::ClassNode*>(node)) {
        processClassNode(classNode);
        return;
    }

    // Check if it's an interface node
    if (auto* interfaceNode = dynamic_cast<ast::nodes::classes::InterfaceNode*>(node)) {
        processInterfaceNode(interfaceNode);
        return;
    }

    // Check if it's a function node
    if (auto* functionNode = dynamic_cast<ast::nodes::functions::FunctionNode*>(node)) {
        processFunctionNode(functionNode);
        return;
    }

    if (auto* annotation = dynamic_cast<ast::nodes::annotations::AnnotationDeclarationNode*>(node)) {
        processAnnotationDeclaration(*annotation);
        return;
    }
}

// MYT-533 - `annotation Foo { ... }`, registered the way the compiler does
// (BytecodeCompiler::visitAnnotationDeclarationNode): never over a name the
// registry already has, which keeps the built-ins Environment::initialize
// registered.
void SymbolRegistrationVisitor::processAnnotationDeclaration(
    const ast::nodes::annotations::AnnotationDeclarationNode& node) {
    auto registry = environment_ ? environment_->getAnnotationRegistry() : nullptr;
    if (!registry || registry->hasAnnotation(node.getName())) return;
    registry->registerAnnotation(node.getName(), runtimeTypes::klass::annotationDefinitionOf(node));
}

void SymbolRegistrationVisitor::recordSymbol(const std::string& key,
                                             const errors::SourceLocation& location,
                                             const std::string& owner) {
    symbolLocations_[key] = SymbolLocationInfo{
        currentUri_,
        location.getLine() - 1,    // Convert 1-based to 0-based for LSP
        location.getColumn() - 1,
        owner                      // declaring class; "" for top-level symbols
    };
}

void SymbolRegistrationVisitor::registerMethods(const ast::nodes::classes::ClassNode& classNode,
                                                runtimeTypes::klass::ClassDefinition& classDef) {
    const auto& className = classNode.getClassName();
    for (const auto& method : classNode.getMethods()) {
        auto* methodNode = dynamic_cast<ast::nodes::classes::MethodNode*>(method.get());
        if (!methodNode) continue;

        auto methodDef = buildMethodDefinition(*methodNode);
        if (methodNode->getIsStatic()) {
            classDef.addStaticMethod(methodNode->getName(), methodDef);
        } else {
            classDef.addInstanceMethod(methodNode->getName(), methodDef);
        }
        // Key format: "ClassName.methodName"
        recordSymbol(className + "." + methodNode->getName(), methodNode->getLocation(), className);
    }
}

void SymbolRegistrationVisitor::registerFields(const ast::nodes::classes::ClassNode& classNode,
                                               runtimeTypes::klass::ClassDefinition& classDef) {
    const auto& className = classNode.getClassName();
    for (const auto& field : classNode.getFields()) {
        auto* fieldNode = dynamic_cast<ast::nodes::classes::FieldNode*>(field.get());
        if (!fieldNode) continue;

        auto fieldDef = buildFieldDefinition(*fieldNode);
        if (fieldNode->getIsStatic()) {
            classDef.addStaticField(fieldNode->getName(), fieldDef);
        } else {
            classDef.addInstanceField(fieldNode->getName(), fieldDef);
        }
        // Key format: "ClassName.fieldName"
        recordSymbol(className + "." + fieldNode->getName(), fieldNode->getLocation(), className);
    }
}

void SymbolRegistrationVisitor::processClassNode(ast::ASTNode* node) {
    auto* classNode = dynamic_cast<ast::nodes::classes::ClassNode*>(node);
    if (!classNode || !environment_ || !environment_->getClassRegistry()) return;

    const auto& className = classNode->getClassName();
    try {
        auto classDef = std::make_shared<runtimeTypes::klass::ClassDefinition>(
            className,
            classNode->getGenericParameters());
        classDef->setFinal(classNode->isFinal());
        classDef->setAbstract(classNode->isAbstract());
        classDef->setValueClass(classNode->isValueClass());

        // The parent is recorded by NAME only (with its generic arguments);
        // the LSP never links it — see analysis/TypeHierarchy.hpp.
        if (classNode->hasParentClass()) {
            classDef->setParentClassName(classNode->getParentClassName());
        }
        for (const auto& interfaceName : classNode->getImplementedInterfaces()) {
            classDef->addImplementedInterface(interfaceName);
        }

        registerMethods(*classNode, *classDef);
        registerFields(*classNode, *classDef);

        // MYT-357 — register constructors so hover/sig-help can resolve
        // `new Foo(...)` to a real ConstructorDefinition with params.
        for (const auto& ctorNode : classNode->getConstructors()) {
            auto* ctor = dynamic_cast<ast::nodes::classes::ConstructorNode*>(ctorNode.get());
            if (!ctor) continue;
            classDef->addConstructor(std::make_shared<runtimeTypes::klass::ConstructorDefinition>(
                ctor->getParametersWithTypes(),
                ctor->getBody(),
                ctor->getAccessModifier()));
        }
        // An imported file has not been through the Lombok pass.
        if (classNode->hasAnnotation("NoArgsConstructor") && !classDef->getConstructors().empty()
            && !optimizer::passes::lombok::LombokPolicy::hasNoArgConstructor(classNode)) {
            classDef->addConstructor(std::make_shared<runtimeTypes::klass::ConstructorDefinition>(
                std::vector<std::pair<std::string, value::ParameterType>>{}, nullptr));
        }

        environment_->registerClass(className, classDef);
        recordSymbol(className, classNode->getLocation(), "");
    } catch (const std::exception&) {
        // Silently ignore registration errors in LSP mode
    }
}

void SymbolRegistrationVisitor::processInterfaceNode(ast::ASTNode* node) {
    auto* interfaceNode = dynamic_cast<ast::nodes::classes::InterfaceNode*>(node);
    if (!interfaceNode || !environment_) return;

    const auto& interfaceName = interfaceNode->getName();

    // Register interface in the environment's class registry
    if (environment_->getClassRegistry()) {
        try {
            // Create a basic interface definition for the LSP
            auto interfaceDef = std::make_shared<runtimeTypes::klass::InterfaceDefinition>(
                interfaceName,
                interfaceNode->getGenericParameters()
            );

            // Register parent interfaces
            for (const auto& parentInterface : interfaceNode->getExtendedInterfaces()) {
                interfaceDef->addExtendedInterface(parentInterface);
            }

            // Register method signatures from the interface
            for (const auto& method : interfaceNode->getMethods()) {
                // Cast to FunctionNode to extract method signature details
                auto* functionNode = dynamic_cast<ast::nodes::functions::FunctionNode*>(method.get());
                if (functionNode) {
                    interfaceDef->addMethodSignature(buildSignature(*functionNode));

                    // MYT-362 — emit `InterfaceName.methodName` symbolLocations
                    // entry so DocumentManager::findDefinition's `methodKey`
                    // lookup hits for chained calls whose receiver type is
                    // an interface. Mirrors processClassNode's class-method
                    // branch above.
                    recordSymbol(interfaceName + "." + functionNode->getName(),
                                 functionNode->getLocation(), interfaceName);
                }
            }

            environment_->registerInterface(interfaceName, interfaceDef);

            recordSymbol(interfaceName, interfaceNode->getLocation(), "");

        } catch (const std::exception&) {
            // Silently ignore registration errors in LSP mode
        }
    }
}

void SymbolRegistrationVisitor::processFunctionNode(ast::ASTNode* node) {
    auto* functionNode = dynamic_cast<ast::nodes::functions::FunctionNode*>(node);
    if (!functionNode || !environment_) return;

    const auto& functionName = functionNode->getName();

    // Register function in the environment's function registry
    if (environment_->getFunctionRegistry()) {
        try {
            // MYT-357 — pass returnClassName when the function returns an
            // object type so hover can render the class name instead of "object".
            // MYT-496 — the full spelling ("List<Int>"), like every other
            // registered type; this one is display-only.
            std::string retClassName;
            if (functionNode->getReturnType() == value::ValueType::OBJECT) {
                if (auto genRet = functionNode->getGenericReturnType()) {
                    retClassName = genRet->toString();
                }
            }
            auto funcDef = std::make_shared<runtimeTypes::global::FunctionDefinition>(
                functionName,
                functionNode->getReturnType(),
                retClassName,
                functionNode->getParameterTypes()
            );

            funcDef->setIsAsync(functionNode->getIsAsync());
            funcDef->setGenericTypeParameters(functionNode->getGenericTypeParameters());

            // MYT-359 — attach UnifiedType so ReceiverTypeResolver can chain
            // off `getFoo().method()` without re-parsing the declaration.
            if (auto unifiedRet = analysis::unifiedTypeOf(functionNode->getGenericReturnType().get())) {
                funcDef->setUnifiedReturnType(unifiedRet);
            }

            environment_->registerFunction(functionName, funcDef);

            recordSymbol(functionName, functionNode->getLocation(), "");

        } catch (const std::exception&) {
            // Silently ignore registration errors in LSP mode
        }
    }
}

} // namespace mtype::lsp
