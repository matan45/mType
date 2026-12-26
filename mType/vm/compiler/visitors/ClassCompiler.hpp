#pragma once
#include "CompilerContext.hpp"
#include "MethodCompilerHelper.hpp"
#include "ParameterValidator.hpp"
#include "../overload/OverloadResolutionHelper.hpp"
#include "../../../ast/nodes/classes/ClassNode.hpp"
#include "../../../ast/nodes/classes/MethodNode.hpp"
#include "../../../ast/nodes/classes/ConstructorNode.hpp"
#include "../../../ast/nodes/classes/FieldNode.hpp"
#include "../../../ast/nodes/classes/NewNode.hpp"
#include "../../../ast/nodes/classes/MemberAccessNode.hpp"
#include "../../../ast/nodes/statements/MemberAssignmentNode.hpp"
#include "../../../ast/nodes/classes/MethodCallNode.hpp"
#include "../../../ast/nodes/classes/SuperConstructorCallNode.hpp"
#include "../../../ast/nodes/classes/SuperMethodCallNode.hpp"
#include "../../../value/ValueType.hpp"
#include "../../../environment/registry/ConstructorDefinition.hpp"
#include <memory>
#include <unordered_map>

namespace vm::compiler::visitors
{
    class InstanceCallee;
    class ValueFieldWriteBack;

    /**
     * Compiles class-related nodes to bytecode
     * Handles: classes, fields, object creation, member access, method calls
     * Delegates method/constructor compilation to MethodCompilerHelper
     */
    class ClassCompiler
    {
    public:
        explicit ClassCompiler(CompilerContext& context);
        ~ClassCompiler() = default;

        // Class compilation methods
        value::Value compileClass(ast::ClassNode* node);
        value::Value compileMethod(ast::MethodNode* node);
        value::Value compileConstructor(ast::ConstructorNode* node);
        value::Value compileField(ast::FieldNode* node);
        value::Value compileNew(ast::NewNode* node);
        value::Value compileMemberAccess(ast::MemberAccessNode* node);
        value::Value compileMemberAssignment(ast::MemberAssignmentNode* node);
        // MYT-612: the parts of compileMemberAssignment.
        void compileElementFieldAssignment(ast::MemberAssignmentNode* node);
        void compileObjectFieldAssignment(ast::MemberAssignmentNode* node, bool safe);
        // `valueFirst`: see ValueFieldWriteBack::emitValueFirst.
        void compileValueObjectFieldAssignment(ast::MemberAssignmentNode* node, bool safe, bool valueFirst,
                                               ValueFieldWriteBack& writeBack);
        void emitCompoundFieldRead(ast::MemberAssignmentNode* node, ValueFieldWriteBack* valueFirst);
        // `receiver.field` with the receiver on top of the stack.
        void emitFieldRead(ast::ASTNode* receiver, const std::string& field, ast::ASTNode* site);
        void noteMemberStore(ast::MemberAssignmentNode* node);
        value::Value compileMethodCall(ast::MethodCallNode* node);
        value::Value compileSuperConstructorCall(ast::SuperConstructorCallNode* node);
        value::Value compileThisConstructorCall(ast::ThisConstructorCallNode* node);
        value::Value compileSuperMethodCall(ast::SuperMethodCallNode* node);
        // Throws when `super.m()` chose a private method.
        void requireSuperAccess(const std::string& parentType, const std::string& callName,
                                const ast::SuperMethodCallNode* node) const;
        value::Value compileSuperMemberAccess(ast::SuperMemberAccessNode* node);
        value::Value compileSuperMemberAssignment(ast::SuperMemberAssignmentNode* node);

    private:
        CompilerContext& ctx;
        std::unique_ptr<MethodCompilerHelper> methodHelper;
        std::unique_ptr<ParameterValidator> paramValidator;
        std::unique_ptr<overload::OverloadResolutionHelper> overloadResolver;

        // Helper methods for compileNew
        std::vector<std::string> parseAndValidateGenericTypeArguments(const std::string& fullClassName,
                                                                       const ast::SourceLocation& location);
        // The constructor of `classDef` that a call with these arguments runs,
        // checked against them; `bindings` are the class's type arguments.
        const runtimeTypes::klass::ConstructorDefinition* selectConstructor(
            const runtimeTypes::klass::ClassDefinition& classDef,
            const std::vector<std::unique_ptr<ast::ASTNode>>& arguments,
            const std::unordered_map<std::string, std::string>& bindings, const ast::SourceLocation& location);
        // MYT-721: the arguments of a constructor, converted to its parameters'
        // types (boxed, unboxed, widened); shared by `new`, `super(...)` and
        // `this(...)`. Class and constructor are null when they are not known.
        void emitConstructorArguments(const std::vector<std::unique_ptr<ast::ASTNode>>& arguments,
                                      const runtimeTypes::klass::ClassDefinition* classDef,
                                      const runtimeTypes::klass::ConstructorDefinition* constructor,
                                      const std::unordered_map<std::string, std::string>& bindings);
        // Selects and checks the constructor of `target` that `super(...)` or
        // `this(...)` calls and emits the arguments and the call.
        // `targetType` is the class as written ("Crate<Int>").
        // Returns the constructor, nullptr when `target` declares none.
        const runtimeTypes::klass::ConstructorDefinition* emitConstructorDelegation(
            bytecode::OpCode opcode, ast::ASTNode* node,
            const std::vector<std::unique_ptr<ast::ASTNode>>& arguments,
            const std::shared_ptr<runtimeTypes::klass::ClassDefinition>& target, const std::string& targetType);
        // `this(...)` calls that come back to the constructor they started in
        // never end. The link name of each constructor that calls another one,
        // and of the one it calls.
        std::unordered_map<std::string, std::string> thisCallTargets;
        void requireThisCallEnds(const runtimeTypes::klass::ConstructorDefinition& target,
                                 const std::string& className, const ast::SourceLocation& location);
        void emitNewObjectBytecode(ast::NewNode* node, const std::string& fullClassName,
                                  const runtimeTypes::klass::ConstructorDefinition* constructor,
                                  const std::unordered_map<std::string, std::string>& genericTypeBindings);
        // MYT-543: `new X(...)` must see the chosen constructor: a private
        // one only from inside X, a protected one from X or a subclass. The
        // same rule the runtime applies (ObjectInstanceHelper_New), checked
        // at compile time so an inaccessible `new` fails even when it never
        // runs. Throws AccessViolationException.
        void validateConstructorAccess(const std::string& baseClassName,
                                       const runtimeTypes::klass::ConstructorDefinition& constructor,
                                       const ast::SourceLocation& location);

        // compileMethodCall helpers
        void compileStaticMethodCall(ast::MethodCallNode* node);
        void compileInstanceMethodCall(ast::MethodCallNode* node);
        // The type an instance call is checked and resolved on; "" when it is
        // not known. Object for its methods on a receiver that is no class.
        std::string instanceReceiverType(const ast::MethodCallNode& node) const;
        void validateInstanceCall(ast::MethodCallNode* node, const std::string& receiverType,
                                  const InstanceCallee& callee);
        // The call itself, with the receiver and the arguments on the stack.
        void emitInstanceCall(ast::MethodCallNode* node, const InstanceCallee& callee, const std::string& callName,
                              bool receiverMayBeNull);
        // MYT-631: compileInstanceMethodCall, with the receiver written back
        // when the call changes a value object held in a variable, a field
        // or an array element (ValueFieldWriteBack::emitCall).
        void compileInstanceCallWithWriteBack(ast::MethodCallNode* node);
        // MYT-547: `x.getClass()` -> CALL __reflect_getClassMirror(x)
        // (types::GetClassIntrinsic); `super.getClass()` -> the same on this.
        void compileGetClassCall(ast::MethodCallNode* node);
        bool tryCompileSuperGetClass(ast::SuperMethodCallNode* node);
        void requireAccessibleSuperField(const std::string& memberName, const ast::SourceLocation& location) const;

        // The name an instance call compiles to: the mangled overload of the
        // receiver's class, or the plain name when only the run knows it.
        std::string resolveInstanceCallName(ast::MethodCallNode* node, const std::string& receiverType);

        // MYT-534: compile-time "method exists" check for an instance-call
        // receiver. One typed by a type parameter declared in an enclosing
        // class/method/function scope, whatever its spelling (Item, Elem, T1),
        // is checked against the parameter's bounds and Object.
        void validateReceiverMethodExists(const std::string& objectClassName,
                                          const std::string& methodName,
                                          size_t argCount,
                                          const ast::SourceLocation& location);
        void validateTypeParameterMethod(const std::string& typeParameter,
                                         const std::string& methodName,
                                         size_t argCount,
                                         const ast::SourceLocation& location);
        // A call on a primitive runs the method of its box class: checked
        // against that class when the program has it.
        void validatePrimitiveReceiverMethod(ast::MethodCallNode* node);

        // Check if receiver expression is known to be non-nullable
        bool isReceiverNonNullable(ast::ASTNode* receiverNode);
        void requireNonNullCallReceiver(const ast::MethodCallNode& node);
        // A plain `.` needs a receiver that is not null, an element of an
        // `Int?[]` too (MYT-749). `access`: "access" or "assign".
        void requireNonNullFieldReceiver(ast::ASTNode* receiver, const std::string& access,
                                         const std::string& fieldName, const ast::SourceLocation& location);

        // MYT-606: compiles a value stored into `receiverType`'s field; an
        // array literal takes the field's element type.
        void compileFieldValue(const std::string& receiverType, const std::string& fieldName,
                               ast::ASTNode* value);

        // Phase 2 (allocation perf): intersect definite-assignment sets across
        // all constructors of the class and push the result onto ClassDefinition.
        void computeSkipDefaultInitFields(ast::ClassNode* node);

        // Phase 3 (allocation perf): flag trivial constructors for the
        // VM's fast-path copy-args-into-fields path.
        void markTrivialConstructors(ast::ClassNode* node);

        // MYT-290: emit a synthetic function that owns this class's static
        // field initializer bytecode. Startup paths invoke these explicitly.
        void compileStaticInitializer(ast::ClassNode* node);

        // MYT-228: emit BIND_TYPE_ARGS just before a method-call's terminal
        // CALL_*. `bindings` maps each callee-side method-level generic
        // parameter name to its resolved value (concrete name OR an outer
        // type-param name to forward from the caller's frame). No-op if
        // bindings is empty. Identical operand layout to
        // FunctionCallHelper::emitBindTypeArgsIfNeeded. Forward-from-caller
        // detection delegates to isTypeParamInScope (GenericScopeHelper.hpp).
        // MYT-602: `S::m<A, B>(...)` explicit type arguments bound to the
        // static method's type parameters (empty without type arguments).
        std::unordered_map<std::string, std::string> staticCallTypeArgBindings(
            ast::MethodCallNode* node,
            const bytecode::BytecodeProgram::FunctionMetadata* methodMetadata,
            const std::string& className,
            const std::string& methodName) const;

        void emitBindTypeArgsForMethodCall(
            ast::ASTNode* node,
            const std::unordered_map<std::string, std::string>& bindings);
    };
}
