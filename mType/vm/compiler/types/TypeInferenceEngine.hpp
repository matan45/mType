#pragma once
#include "../../../ast/ASTNode.hpp"
#include <cstddef>
#include "../../../ast/nodes/classes/ClassNode.hpp"
#include "../../../value/ValueType.hpp"
#include "../../../value/ParameterType.hpp"
#include "../../bytecode/BytecodeProgram.hpp"
#include "../../../environment/Environment.hpp"
#include "../variables/VariableTracker.hpp"
#include "../variables/GlobalVariableRegistry.hpp"
#include "../../../token/TokenType.hpp"
#include "ConditionalType.hpp"
#include "ElementAccess.hpp"
#include "ExpectedTypeContext.hpp"
#include "LibraryFunctionSignatures.hpp"
#include "NullFlowMemo.hpp"
#include "NullNarrowingTracker.hpp"
#include <functional>
#include <string>
#include <memory>
#include <optional>
#include <set>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

namespace ast::nodes::expressions
{
    class ArrayCreationNode;
    class ArrayLiteralNode;
    class AwaitExpression;
    class TernaryExpNode;
}

namespace vm::compiler::overload
{
    struct MethodChoice;
}

namespace vm::compiler::types
{
    /**
     * Performs type inference for expressions
     * Determines the ValueType and class name for any expression node
     */
    class TypeInferenceEngine
    {
        // What is known about an operation besides its type and class name.
        struct Answers
        {
            std::optional<bool> mayBeNull;  // the result of a call
            std::optional<bool> isKnownNonNull;
            // What a call runs: the method, or the name of the free function.
            std::optional<std::shared_ptr<runtimeTypes::klass::MethodDefinition>> method;
            std::optional<std::string> function;
            std::optional<ConditionalType::Result> conditional;
            // The inferred type arguments of a call; none when they are not known.
            std::optional<std::vector<std::string>> typeArguments;
            std::optional<std::string> openType;
            std::optional<std::string> created;  // the type of a `new K<>(...)`
            std::unordered_map<std::string, std::string> forTargets;  // typeForTarget
        };
        struct Inferences
        {
            std::unordered_map<const ast::ASTNode*, value::ValueType> types;
            std::unordered_map<const ast::ASTNode*, std::string> classNames;
            std::unordered_map<const ast::ASTNode*, Answers> answers;

            void merge(Inferences& other)
            {
                types.merge(other.types);
                classNames.merge(other.classNames);
                answers.merge(other.answers);
            }
        };
        struct NestedConditional
        {
            NullFlowState state;
            Answers answers;
        };
        using NestedConditionals = std::unordered_map<const ast::ASTNode*, NestedConditional>;

    public:
        TypeInferenceEngine(
            const bytecode::BytecodeProgram& program,
            std::shared_ptr<environment::Environment> environment,
            const variables::VariableTracker& variableTracker,
            const variables::GlobalVariableRegistry& globalRegistry
        );

        ~TypeInferenceEngine() = default;

        // Type inference methods
        value::ValueType inferExpressionType(ast::ASTNode* node) const;
        std::string inferExpressionClassName(ast::ASTNode* node) const;
        // The same as an operator reads it: Int for a `T extends Int`.
        std::string inferOperandClassName(ast::ASTNode* operand) const;
        // The type an argument gives to a type parameter ("int", "Animal[]",
        // "Dog"); "" when it is not known. `box(1)` gives a `Box<Int>`: as an
        // argument, it is compiled as what the call around it expects.
        std::string argumentTypeName(ast::ASTNode* argument) const;
        // The same for each argument of a call of `callee`. A literal `[1, 2]`
        // is an Int[] where the parameter is an array of a type parameter: it
        // is built as the parameter's type. With a `?` for one that may be null
        // where the parameter is a type parameter.
        // With `mayStayOpen`, for `new K<>([dog, cat])`, a literal of several
        // types says nothing: what it is an array of, the target knows better.
        std::vector<std::string> argumentTypeNames(const std::vector<std::unique_ptr<ast::ASTNode>>& arguments,
                                                   const bytecode::BytecodeProgram::FunctionMetadata& callee,
                                                   bool mayStayOpen = false) const;

        // MYT-752, TypeInferenceEngine_Target.cpp. The class of `value` where a
        // `target` is expected: its own, and when that does not fit, the one it
        // has there: `box(new Dog())` is a Box<Dog>, and a Box<Animal> for one.
        // Asked for a value that is not compiled yet: it has to be compiled
        // with that target.
        std::string classNameFor(ast::ASTNode* value, const std::string& target) const;
        // The second one alone; "" when it has none that fits.
        std::string typeForTarget(ast::ASTNode* value, const std::string& target) const;

        using TypeArguments = std::unordered_map<std::string, std::string>;
        using Arguments = std::vector<std::unique_ptr<ast::ASTNode>>;
        using Signature = bytecode::BytecodeProgram::FunctionMetadata;

        // What to make of arguments that disagree where no target says the type:
        // an error; the nearest type they share, when all of them fit that (Animal
        // for `new Pair<>(dog, cat)`); or that, and nothing where a primitive and
        // another value share none (`new Pair<>(5, "s")`).
        enum class Widen { NO, TO_SHARED, OR_LEAVE_OPEN };

        // What the arguments of a call of `callee` say, `types` being their
        // argumentTypeNames. Throws a TypeException when they disagree. A
        // `new K<>(...)` among them takes the type arguments of the others when
        // it fits them: `same(new K<>(dog), animals)`.
        TypeArguments typeArgumentsSaid(const Arguments& arguments, const Signature& callee,
                                        const std::vector<std::string>& types,
                                        const ast::SourceLocation& location, Widen widen = Widen::NO) const;
        // What `target` says of a call whose result is a `result`, when all
        // arguments fit that (overload::TargetTypeArguments).
        std::optional<TypeArguments> typeArgumentsForTarget(const Signature& callee, const std::string& result,
                                                            const std::string& target, const Arguments& arguments,
                                                            bool mayStayOpen) const;
        // How far the arguments of a call may be widened: a `new K<>(...)`, or a
        // call that has one among them, could always be written with its type.
        Widen widenFor(const Arguments& arguments, bool mayStayOpen) const;
        bool takesArguments(const Signature& callee, const TypeArguments& typeArguments,
                            const Arguments& arguments) const;
        // Whether each branch that is a `new K<>(...)` may be a `type`.
        bool diamondsMayBe(ast::nodes::expressions::TernaryExpNode* ternary, const std::string& type) const;

        // Keeps what is inferred while the compiler goes down a chain: from
        // `a + b + c` to its left operands, from `f(g(h(x)))` to the call that
        // each argument is. Each one asks for the types of all below it; nothing
        // is compiled and no narrowing or binding changes on the way down, so
        // the answers of the first level hold for all. endChain() before
        // anything else is compiled, and after it.
        class ChainScope
        {
        public:
            explicit ChainScope(const TypeInferenceEngine& engine) : engine(engine)
            {
                engine.chainOpen = true;
            }
            ~ChainScope() { engine.endChain(); }
            ChainScope(const ChainScope&) = delete;
            ChainScope& operator=(const ChainScope&) = delete;

        private:
            const TypeInferenceEngine& engine;
        };
        void endChain() const;
        // Called before an operand, a receiver or an argument is compiled: ends
        // the chain unless the operand goes on with it (and ends it), or is a
        // variable or a literal, which changes nothing.
        void goDownTo(ast::ASTNode* operand) const;

        // While a conditional compiles, the answers about those nested in it are
        // kept with the state each of them starts from: each level of
        // `a ? b : c ? d : ...` asks for all below it, and none of it is compiled
        // yet. Not for a lambda inside, which may compile for several types.
        class ConditionalScope
        {
        public:
            enum class Kind { Conditional, Lambda };

            ConditionalScope(const TypeInferenceEngine& engine, Kind kind)
                : engine(engine), outer(engine.nestedConditionals)
            {
                if (kind == Kind::Lambda || !outer)
                {
                    engine.nestedConditionals = kind == Kind::Lambda ? nullptr : &own;
                }
            }
            ~ConditionalScope() { engine.nestedConditionals = outer; }
            ConditionalScope(const ConditionalScope&) = delete;
            ConditionalScope& operator=(const ConditionalScope&) = delete;

        private:
            const TypeInferenceEngine& engine;
            NestedConditionals* const outer;
            NestedConditionals own;
        };
        // A variable was declared, which a conditional not compiled yet may read.
        void forgetNestedConditionals() const
        {
            if (nestedConditionals)
            {
                nestedConditionals->clear();
            }
        }

        // The type and class name of the operations, whether a call may be null
        // and its type arguments, as inferred during one outermost inference.
        // Inferring `a + b` asks for each operand's type, and BoxOperatorPlan and
        // the class-name inference ask again; a call asks for its receiver and,
        // once per candidate overload, for its arguments. So a chain was inferred 2^n times: 24 terms of a sum took
        // 30 seconds to compile, 12 `.map(...)` over a minute. The results are
        // kept only while the outermost call runs, or a ChainScope keeps
        // them; nothing they depend on changes meanwhile (inference does not
        // modify the compiler's state).
        class InferenceScope
        {
        public:
            explicit InferenceScope(const TypeInferenceEngine& engine) : engine(engine)
            {
                ++engine.inferenceDepth;
            }
            ~InferenceScope()
            {
                if (--engine.inferenceDepth == 0 && !engine.chainOpen)
                {
                    engine.forgetInferences();
                }
            }
            InferenceScope(const InferenceScope&) = delete;
            InferenceScope& operator=(const InferenceScope&) = delete;

        private:
            const TypeInferenceEngine& engine;
        };

        // Sets the kept inferences aside while something is inferred in
        // another state of what is known about null (the right operand of
        // `&&` under the facts of the left one), and goes on with those of
        // that state: `f(k != null ? f(k != null ? ... : k) : k)` asks for
        // each inner call several times.
        class SeparateInferenceScope
        {
        public:
            SeparateInferenceScope(const TypeInferenceEngine& engine, const NullFlowState& state)
                : engine(engine), state(state)
            {
                if (auto kept = engine.inferencesOfStates.extract(state); !kept.empty())
                {
                    inferences = std::move(kept.mapped());
                }
                swapWithEngine();
            }
            ~SeparateInferenceScope()
            {
                swapWithEngine();
                if (engine.keepsInferences())
                {
                    engine.inferencesOfStates[state].merge(inferences);
                }
            }
            SeparateInferenceScope(const SeparateInferenceScope&) = delete;
            SeparateInferenceScope& operator=(const SeparateInferenceScope&) = delete;

        private:
            void swapWithEngine()
            {
                inferences.types.swap(engine.typeMemo);
                inferences.classNames.swap(engine.classNameMemo);
                inferences.answers.swap(engine.answerMemo);
            }

            const TypeInferenceEngine& engine;
            const NullFlowState state;
            Inferences inferences;
        };

        // Kept as long as the inferences are.
        NullFlowMemo& nullFlowMemo() const { return flowMemo; }

        // Nullability inference - returns true if expression may evaluate to null
        bool inferExpressionNullable(ast::ASTNode* node) const;
        // MYT-749: whether `node` certainly has a value: stored into a `V?` it
        // narrows it. Not the opposite of the above, which is false for a value
        // nothing is known about: an array element (it may never have been set)
        // and what the type parameter of a class stands for (Map.get gives null
        // for a miss).
        bool isKnownNonNull(ast::ASTNode* node) const;

        // Whether `value` is a call such as `id(5)` that gives an object where
        // `target` ("Object") is expected: its type parameter is Int there, not
        // int. Asked for a value that is not compiled yet.
        bool givesBoxFor(ast::ASTNode* value, const std::string& target) const;

        // MYT-609: a call whose declared result is void (it has no value), as
        // opposed to an expression of unknown type; both infer as VOID. Also a
        // call whose `T` is void, and the `await` of a Promise<void>.
        bool isVoidCall(ast::ASTNode* node) const;
        std::string declaredMethodCallReturnType(ast::MethodCallNode* methodCall) const;

        // MYT-619: what the static type of an expression says about it being
        // an array. A method call whose type is not inferred (an unbound
        // `T[]`) is judged by its declared return type.
        using ArrayShape = ElementAccess::ArrayShape;
        ArrayShape staticArrayShape(ast::ASTNode* expr) const;

        // MYT-611: the parameter types of the interface method a call on
        // `receiverType` names (declared by that interface or one it
        // extends), seen through the type arguments of the receiver and of
        // the call: `T` of Consumer<T>.accept is `Num` on a Consumer<Num>. An
        // entry is "" when they leave a type parameter of it open. nullopt
        // when the receiver is not an interface or has no such method.
        std::optional<std::vector<std::string>> interfaceMethodParameterTypeNames(
            const std::string& receiverType, const std::string& methodName, size_t argCount,
            const std::vector<std::string>& typeArguments = {}) const;

        // MYT-613: the signature of the class method a resolved call name
        // stands for ("Holder::put/Box", "Holder::make$static"), as function
        // metadata built from the class definition's declared types. For a
        // method the program being compiled holds no function metadata for:
        // one of a class loaded from a library's metadata, an abstract
        // method. Never registered in the program: for checks and inference
        // only. Null when there is no such class or method, or its record is
        // untyped.
        const bytecode::BytecodeProgram::FunctionMetadata* classMethodSignature(
            const std::string& resolvedName, size_t argCount) const;

        // The function or static method a resolved call name ("f/int",
        // "Cls::m/int$static") stands for: the program's, a native, or the
        // signature of a linked library's. nullptr when it is unknown.
        const bytecode::BytecodeProgram::FunctionMetadata* calledFunction(const std::string& resolvedName,
                                                                          size_t argCount) const;

        static std::vector<std::string> namesOf(const std::vector<ast::GenericTypeParameter>& parameters);

        // Whether the class has or inherits an instance method with that name
        // and number of parameters.
        bool hasInstanceMethod(const std::string& className, const std::string& methodName, size_t argCount) const;

        // MYT-597: the names of the method-level type parameters (`R` of
        // `function <R> drainTo(...)`) that same interface method declares,
        // in order; empty for a non-generic method. nullopt when the receiver
        // is not an interface or has no such method.
        std::optional<std::vector<std::string>> interfaceMethodTypeParameters(
            const std::string& receiverType, const std::string& methodName, size_t argCount) const;

        // MYT-615: whether each parameter of that same interface method takes
        // null: it is declared `?`, or it is a type parameter the receiver
        // binds to a nullable type (`T item` of a `Sink<Apple?>`). Empty when
        // the receiver is not an interface or has no such method.
        std::vector<bool> interfaceMethodParametersTakeNull(
            const std::string& receiverType, const std::string& methodName, size_t argCount,
            const std::vector<std::string>& typeArguments = {}) const;

        // MYT-614: what that same call expects of each argument, for the call
        // site (boxing, widening, lambda and array-literal target types), seen
        // through the receiver: `T` of Collection<T>.add is `Int` on a
        // List<Int>. nullopt as above.
        std::optional<std::vector<ExpectedParameter>> interfaceMethodExpectedParameterTypes(
            const std::string& receiverType, const std::string& methodName, size_t argCount,
            const std::vector<std::string>& typeArguments) const;

        // MYT-614: the parameter counts `methodName` is declared with by the
        // interface `receiverType` names or one it extends, ascending. Empty
        // when the receiver is not an interface or declares no such method.
        std::vector<size_t> interfaceMethodArities(
            const std::string& receiverType, const std::string& methodName) const;

        // MYT-608: the one spelling of a null-fact key (NullFactKey): a key
        // rooted at a bare field name of the current class (`f`, `f.g`) is
        // spelled from `this`, so a check on `f` and a read of `this.f` meet. So
        // is `super.f`, unless the class declares a field `f` of its own.
        std::string canonicalNullKey(const std::string& key) const;

        // MYT-749: `value` is evaluated now: whether it may be null is what it
        // is at this point. It is asked again when the call or the conditional
        // around it has been compiled, and what follows `value` in there may
        // have assigned what it reads: `pick(k, id(k = new Node()))`.
        void keepNullness(ast::ASTNode* value);
        void forgetKeptNullness() { keptNullness.clear(); }

        // Whether one of the elements of an array literal may be null.
        bool mayHoldNull(const std::vector<std::unique_ptr<ast::ASTNode>>& elements) const;

        // Returns true if the expression is the null literal, possibly wrapped in
        // any number of cast expressions. Casts cannot launder null into a non-
        // nullable target — null-assignment validation must see through them.
        static bool isEffectivelyNullLiteral(ast::ASTNode* node);

        // Set null narrowing tracker for smart cast awareness. Inference opens
        // and closes scopes in it (the arms of a conditional expression).
        void setNullNarrowingTracker(NullNarrowingTracker* tracker);

        // The bounds of a type parameter in scope at the current compile point;
        // nullopt for any other name. Set by BytecodeCompiler.
        using TypeParameterBounds = std::function<std::optional<std::vector<std::string>>(const std::string&)>;
        void setTypeParameterBounds(TypeParameterBounds bounds) { typeParameterBounds = std::move(bounds); }

        // Whether a type parameter in scope at the current compile point may
        // stand for a type with null. Set by BytecodeCompiler.
        using TypeParameterMayBeNull = std::function<bool(const std::string&)>;
        void setTypeParameterMayBeNull(TypeParameterMayBeNull mayBeNull) { typeParameterMayBeNull = std::move(mayBeNull); }
        const TypeParameterMayBeNull& getTypeParameterMayBeNull() const { return typeParameterMayBeNull; }

        // MYT-750: the overload of a method that a call in the code being
        // compiled runs, for the call itself and for the inference of its type.
        // `receiverType` binds the class's type parameters; "" for a static call.
        overload::MethodChoice resolveMethodCall(
            const std::shared_ptr<runtimeTypes::klass::ClassDefinition>& classDef, const std::string& receiverType,
            const std::vector<std::shared_ptr<runtimeTypes::klass::MethodDefinition>>& overloads,
            const std::vector<value::ParameterType>& argumentTypes,
            const std::vector<std::string>& typeArguments) const;

        // MYT-750: a call on a value typed by a type parameter is one on the
        // bound that declares the method: "An" for `t.name()` with `T extends An`.
        // When several do, their methods are the overloads of the call.
        // `receiverType` itself for any other receiver, for a method that no
        // bound declares, and for one of Object's.
        std::string receiverByBound(const std::string& receiverType, const ast::MethodCallNode& call) const;

        // MYT-750: the name of a call that an interface declares, after that
        // interface: "Sink::put/T". nullopt when the receiver is no interface
        // or has no such method.
        std::optional<std::string> interfaceCallName(const std::string& receiverType, const std::string& methodName,
                                                     size_t argCount) const;

        // The class declaring `method`, walking up from the receiver's class.
        std::string methodOwnerClassName(
            const std::string& receiverType,
            const std::shared_ptr<runtimeTypes::klass::MethodDefinition>& method) const;

        // Knows what is assignable, and the type parameters where the code
        // being compiled stands.
        void setTypeValidator(const TypeValidator* validator);
        const TypeValidator* getTypeValidator() const { return typeValidator; }

        // The types found while an expression was compiled (CompilerContext::resolvedTypes).
        void setResolvedTypes(const std::unordered_map<const ast::ASTNode*, std::string>* types);

        // MYT-744: the type `c ? a : b` leaves (TypeInferenceEngine_Conditional.cpp).
        ConditionalType::Result conditionalType(ast::nodes::expressions::TernaryExpNode* ternary) const;

        // Set current class context for field type inference
        void setCurrentClassContext(ast::ClassNode* classNode, bool instanceMethod, bool staticMethod = false);

        // Overload-resolution argument types: NULL_TYPE for a literal null,
        // class / interface / array names when known, else the value type.
        // MYT-602: public so OverloadResolutionHelper uses the same rules
        // (it lacked the array branch, so array arguments matched as "array").
        std::vector<value::ParameterType> inferArgumentParameterTypes(
            const std::vector<std::unique_ptr<ast::ASTNode>>& arguments) const;

        // The type of a field (own or inherited) seen through `receiverType`;
        // empty when it is not known. `fieldType` may be null.
        std::optional<std::string> receiverFieldTypeName(const std::string& receiverType,
                                                         const std::string& memberName,
                                                         value::ValueType* fieldType) const;

        // A field or method as it is declared: its type names the type
        // parameters of the class or interface that declares it (`ownerType`,
        // "" for a function) and, for a method, its own.
        struct DeclaredMember
        {
            std::string type;
            std::string ownerType;
            std::vector<std::string> typeParameters;
            // Of a method: the bounds of its type parameters, parallel to
            // them, and what it takes, without `this`.
            std::vector<std::vector<std::string>> typeParameterBounds = {};
            std::vector<std::string> parameterTypes = {};
        };
        // The type of a member in the names of the code that uses it: "T" on a
        // Bx<Num> is "Num", also for a member inherited from Bx<Num> (MYT-603),
        // and "Pair<T,W>" of `b.pair<T>(t)` is "Pair<Num,T>". All type
        // parameters are replaced at once: the T written in the call is the
        // caller's, not the one of b's class. nullopt when one of them is not
        // known: a raw receiver, or a call without its type arguments.
        std::optional<std::string> typeSeenByCaller(const DeclaredMember& member, const std::string& receiverType,
                                                    const std::vector<std::string>& typeArguments) const;
        // `this` in a generic class is a "Bx<T>", although it is spelled "Bx".
        std::string withOwnTypeArguments(const std::string& receiverType) const;

        // MYT-752: the generic method that the call names, the chosen one of
        // several overloads, in the names of the caller, to infer its type
        // arguments from. nullopt for any other method. A type parameter with
        // the name of one of the caller's in the receiver's type gets another
        // name.
        std::optional<bytecode::BytecodeProgram::FunctionMetadata> genericMethodSignature(
            ast::MethodCallNode* methodCall, const std::string& receiver) const;

        // MYT-752: the type of an expression that has none for the inferences
        // above because nothing binds a type parameter in it, which has its
        // name of TypeParameterRename: "B_of_callee" for `service.convert(one,
        // x -> x)` with a `<A, B> convert(A value, Function<A, B> f): B`, and
        // "Box<B_of_callee>" for a `service.box(...)` of that. "" for any other
        // expression: its type is known, or nothing is known about it.
        std::string openTypeOf(ast::ASTNode* node) const;
        // What the method takes that is called on such an expression; empty
        // for any other receiver, and for a method its type does not have.
        std::vector<ExpectedParameter> openReceiverParameters(ast::MethodCallNode* methodCall) const;

    private:
        struct OpenCallee
        {
            DeclaredMember member;
            std::string receiver;
            std::vector<std::string> typeArguments;  // of the call, the open ones renamed
        };
        std::string inferOpenType(ast::ASTNode* node) const;
        std::optional<OpenCallee> openCalleeOf(ast::MethodCallNode* methodCall) const;
        std::vector<std::string> openTypeArguments(ast::MethodCallNode* methodCall, const DeclaredMember& method,
                                                   const std::string& receiver) const;
        // Of the argument for a parameter that is the type parameter itself, as
        // the `T` of `service.box(service.box(open))`.
        std::string openArgumentType(ast::MethodCallNode* methodCall, const DeclaredMember& method,
                                     const std::string& typeParameter) const;
        std::string openCallType(ast::MethodCallNode* methodCall) const;
        std::string openFieldType(ast::MemberAccessNode* memberAccess) const;

        // The same as a value type, and as a class or array name ("" for a primitive).
        std::optional<value::ValueType> receiverFieldType(const std::string& receiverType,
                                                          const std::string& memberName) const;
        std::string receiverFieldClassName(const std::string& receiverType, const std::string& memberName) const;

        // `super.f` (TypeInferenceEngine_Super.cpp): the field as the `extends`
        // clause sees it.
        value::ValueType inferSuperFieldType(const std::string& fieldName) const;
        std::string inferSuperFieldClassName(const std::string& fieldName) const;
        bool inferSuperFieldNullable(ast::SuperMemberAccessNode* access) const;
        std::string superReceiverType() const;
        std::string canonicalSuperKey(const std::string& key) const;
        // The key of `path`, which starts at a field of the current class:
        // "this.f.g", or "S::f.g" when S declares the static field f.
        std::string fieldNullKey(const std::string& path) const;

        value::ParameterType argumentParameterType(ast::ASTNode* argument) const;
        // Whether typeForTarget may give a type other than its `own`.
        bool mayHaveTypeOfTarget(ast::ASTNode* argument, const value::ParameterType& own) const;

        const bytecode::BytecodeProgram& program;
        std::shared_ptr<environment::Environment> environment;
        const variables::VariableTracker& variableTracker;
        const variables::GlobalVariableRegistry& globalRegistry;
        NullNarrowingTracker* nullNarrowingTracker = nullptr;
        struct Nullness
        {
            bool mayBeNull;
            bool isKnownNonNull;
        };
        std::unordered_map<const ast::ASTNode*, Nullness> keptNullness;
        const TypeValidator* typeValidator = nullptr;
        const std::unordered_map<const ast::ASTNode*, std::string>* resolvedTypes = nullptr;
        TypeParameterBounds typeParameterBounds;
        TypeParameterMayBeNull typeParameterMayBeNull;
        ast::ClassNode* currentClassNode = nullptr;  // Current class context for field lookup
        bool inInstanceMethod = false;  // Whether we're in an instance method
        bool inStaticMethod = false;    // MYT-608: whether we're in a static method

        // Resolves overloaded function/method metadata by name. Tries an exact
        // lookup first, then a prefix match against mangled names of the form
        // "callName/<paramTypes>", scoring candidates by argument arity and
        // parameter-type compatibility. Returns nullptr if no candidate is found.
        // Used by both static-call (FunctionCallNode) and instance-call
        // (MethodCallNode) type inference paths.
        const bytecode::BytecodeProgram::FunctionMetadata* findOverloadMetadata(
            const std::string& callName,
            size_t argCount,
            const std::vector<std::unique_ptr<ast::ASTNode>>& arguments) const;

        // MYT-608: the name a function call resolves under: an unqualified
        // static call inside a class is "S::m" (UnqualifiedCallTarget).
        std::string callNameInContext(ast::FunctionCallNode* funcCall) const;

        // MYT-718: `this.m(...)` for a bare call of an instance method, the
        // class's own or an inherited one; the bare call has that call's type.
        // nullptr for a static method, a function, or outside an instance method.
        ast::MethodCallNode* callOnThis(ast::FunctionCallNode* funcCall) const;

        // MYT-721: the mangled name ("h/string") of the overload a call to an
        // overloaded free function resolves to; the bare name, which holds
        // whichever overload registered last, when it is not overloaded or
        // none can be chosen.
        std::string freeFunctionOverloadName(ast::FunctionCallNode* funcCall) const;
        std::string resolveFreeFunction(ast::FunctionCallNode* funcCall) const;

        int objectArgumentScore(const std::string& argClassName, const std::string& paramType) const;

        // MYT-608: the function a call by name runs. A static `Cls::m(...)`
        // is the overload its arguments choose; one that `Cls` inherits is
        // looked up on the nearest ancestor declaring `m`.
        const bytecode::BytecodeProgram::FunctionMetadata* findCallMetadata(ast::FunctionCallNode* funcCall) const;

        // Scores one overload candidate for findOverloadMetadata: arity first,
        // then per-argument type compatibility. nullopt when it cannot accept
        // the arguments.
        std::optional<int> scoreOverloadCandidate(
            const bytecode::BytecodeProgram::FunctionMetadata& overload,
            size_t argCount,
            const std::vector<std::unique_ptr<ast::ASTNode>>& arguments) const;

        // Whether the function's declared return type is one of its own type
        // parameters or an array of one (`<T> deserializeAs(...): T`): what it
        // returns depends on the call's type arguments.
        static bool returnsOwnTypeParameter(const bytecode::BytecodeProgram::FunctionMetadata* metadata);

        // What a call of a `<T> ...: T` gives: an Apple for `id<Apple>(x)`, an
        // int for `id(5)`, "void" for `blockOn(p)` with a Promise<void>.
        std::string resultOfOwnTypeParameter(ast::FunctionCallNode* funcCall,
                                             const bytecode::BytecodeProgram::FunctionMetadata& function) const;
        // What a call of `function` returns, a primitive included; "" when a
        // type parameter it names is bound by nothing but the expected type.
        std::string functionCallResult(ast::FunctionCallNode* funcCall,
                                       const bytecode::BytecodeProgram::FunctionMetadata& function) const;
        // The same as an argument of a generic call, with the box classes of
        // primitives: `Box<Int>` for `box(1)`.
        std::string callResultWithBoxes(ast::ASTNode* call) const;
        // What the arguments of `call` say of the type parameters of `function`,
        // in their order, "" where they say nothing; none when they disagree.
        std::vector<std::string> inferredTypeArguments(
            const ast::ASTNode* call, const std::vector<std::unique_ptr<ast::ASTNode>>& arguments,
            const bytecode::BytecodeProgram::FunctionMetadata& function) const;
        // The same by name, without the ones they say nothing about; nullopt when they disagree.
        std::optional<std::unordered_map<std::string, std::string>> saidByArguments(
            const std::vector<std::unique_ptr<ast::ASTNode>>& arguments,
            const bytecode::BytecodeProgram::FunctionMetadata& function, const ast::SourceLocation& location,
            bool mayStayOpen = false) const;
        // How `<T> box(T value): Box<T>` takes the int of `box(1)`.
        enum class Primitives { ONLY_AS_RESULT, AS_BOXES };
        // The type arguments of a call, written or inferred; none when one is
        // not known, or is a primitive that it cannot be.
        std::vector<std::string> typeArgumentsOf(ast::MethodCallNode* methodCall, const DeclaredMember& method,
                                                 const std::string& receiver,
                                                 Primitives primitives = Primitives::ONLY_AS_RESULT) const;
        std::vector<std::string> typeArgumentsOf(ast::FunctionCallNode* funcCall,
                                                 const bytecode::BytecodeProgram::FunctionMetadata& function,
                                                 Primitives primitives = Primitives::ONLY_AS_RESULT) const;
        std::vector<std::string> usableTypeArguments(std::vector<std::string> inferred,
                                                     const bytecode::BytecodeProgram::FunctionMetadata& function,
                                                     Primitives primitives) const;
        // Whether `argument` may be null where `callee` takes a plain `T`.
        bool givesNullToTypeParameter(ast::ASTNode* argument, size_t position,
                                      const bytecode::BytecodeProgram::FunctionMetadata& callee) const;

        // Resolves a "Class::FIELD" scope-qualified name to its static field
        // definition. Returns nullptr when varName is not qualified, names an
        // unregistered class, or the field does not exist. Shared by the type
        // and className inference paths so both resolve static fields the same way.
        std::shared_ptr<runtimeTypes::klass::FieldDefinition>
        resolveQualifiedStaticField(const std::string& varName) const;

        // MYT-722: the static field a bare name reads inside a class (its own
        // or an inherited one); nullptr if none. Its type was unknown, so
        // calls on it went unchecked.
        std::shared_ptr<runtimeTypes::klass::FieldDefinition>
        resolveBareStaticField(const std::string& name) const;

        // Normalizes a field's declared (ValueType, typeName) pair: array forms
        // ([]/Array<...>) collapse to ARRAY and the boxed primitive names
        // (Int/Float/Bool/String) map to their primitive ValueType when they do
        // not name a real class. Shared by instance-field and static-field type
        // inference.
        value::ValueType normalizeFieldValueType(
            value::ValueType type, const std::string& typeName) const;

        // inferExpressionType and inferExpressionClassName for anything but a
        // literal or a variable, without the kept results.
        value::ValueType inferOperationType(ast::ASTNode* node) const;
        std::string inferOperationClassName(ast::ASTNode* node) const;

        // Helper methods for inferExpressionType
        value::ValueType inferLiteralType(ast::ASTNode* node) const;
        value::ValueType inferVariableType(ast::VariableNode* varNode) const;
        value::ValueType inferFunctionCallType(ast::FunctionCallNode* funcCall) const;
        value::ValueType inferUnaryOperationType(ast::UnaryOpNode* unaryOp) const;
        value::ValueType inferCastType(ast::CastExpression* castExpr) const;
        value::ValueType inferMemberAccessType(ast::MemberAccessNode* memberAccess) const;
        value::ValueType inferMethodCallType(ast::MethodCallNode* methodCall) const;
        value::ValueType inferBinaryOperationType(ast::BinaryOpNode* binOp) const;
        value::ValueType inferIndexAccessType(ast::nodes::expressions::IndexAccessNode* indexAccess) const;
        value::ValueType inferTernaryType(ast::nodes::expressions::TernaryExpNode* ternary) const;

        // An assignment used as a value (TypeInferenceEngine_Assignment.cpp);
        // VOID, "" and false for any other node.
        value::ValueType inferAssignmentType(ast::ASTNode* node) const;
        std::string inferAssignmentClassName(ast::ASTNode* node) const;
        bool inferAssignmentNullable(ast::ASTNode* node) const;
        // The value that an assignment stores and leaves; nullptr for any other node.
        static ast::ASTNode* storedValue(ast::ASTNode* node);
        // What is known about it when it is evaluated: after the object and the
        // index that `store` stores to.
        bool askStoredValue(ast::ASTNode* store, ast::ASTNode* value,
                            bool (TypeInferenceEngine::*question)(ast::ASTNode*) const) const;

        // Helper methods for inferExpressionClassName
        std::string inferCastClassName(ast::CastExpression* castExpr) const;
        // MYT-752: "K<Dog>" for `new K<>(dog)`, by its arguments alone while it is
        // not compiled; "K<>" while they do not say it.
        std::string inferNewClassName(ast::NewNode* created) const;
        // The constructors that take as many arguments and may be called here;
        // null for a class that declares none.
        std::vector<const runtimeTypes::klass::ConstructorDefinition*> constructorsFor(
            const ast::NewNode& created, const runtimeTypes::klass::ClassDefinition& classDef) const;
        // The class of a `new K<>(...)` that has type parameters; else null.
        std::shared_ptr<runtimeTypes::klass::ClassDefinition> diamondClass(const ast::ASTNode* value) const;
        // The parts of typeForTarget.
        std::string conditionalForTarget(ast::nodes::expressions::TernaryExpNode* conditional,
                                         const std::string& target) const;
        bool isRefusedByArguments(ast::ASTNode* value, const std::string& target) const;
        std::string diamondForTarget(const ast::NewNode& created, const runtimeTypes::klass::ClassDefinition& classDef,
                                     const std::string& target) const;
        std::string callForTarget(ast::ASTNode* value, const std::string& target) const;
        // A call whose type arguments are not written, if it has any.
        struct OpenCall
        {
            Signature signature;  // in the names of the caller
            const Arguments& arguments;
        };
        std::optional<OpenCall> openCallOf(ast::ASTNode* call) const;
        // The type of `c ? new K<>(dog) : animals`: each branch is what it is for
        // the other. "" when its branches have a type in common, or none is a diamond.
        std::string typeSharedWithDiamond(ast::nodes::expressions::TernaryExpNode* ternary, const std::string& left,
                                          const std::string& right) const;
        // Whether a branch is a `type`, or a call that is one there.
        bool isBranchFor(ast::nodes::expressions::TernaryExpNode* ternary, bool holds, const std::string& type) const;
        // The types of the arguments of a call, as overloads and as
        // TypeArgumentInference::fromArguments take them.
        struct ArgumentTypes
        {
            std::vector<value::ParameterType> types;
            std::vector<std::string> names;
        };
        bool hasDiamond(const Arguments& arguments) const;
        std::optional<TypeArguments> adaptedToOthers(const Arguments& arguments, const Signature& callee,
                                                     const ArgumentTypes& given) const;
        std::optional<TypeArguments> widerTypeArguments(const Signature& callee, const ArgumentTypes& given,
                                                        Widen widen) const;
        // `said` with a `?` that lets every argument fit: `new Pair<>(box, new Box<>(null))`.
        std::optional<TypeArguments> takingNull(const TypeArguments& said, const Signature& callee,
                                                const ArgumentTypes& given, Widen widen) const;
        // `said`, and what `given` says of the others, when every argument fits that.
        std::optional<TypeArguments> whenTaken(TypeArguments said, const Signature& callee, const ArgumentTypes& given,
                                               Widen widen) const;
        // `types` without those of a `T` that a number, a text or a boolean is given for.
        static std::vector<std::string> withoutPrimitives(const Signature& callee, std::vector<std::string> types);
        // What the arguments say of each type parameter, sharedType where they disagree.
        TypeArguments sharedTypeArguments(const Signature& callee, const std::vector<std::string>& types,
                                          bool ofTypeArguments) const;
        // `alone` has the type of one argument, and "" for the others.
        TypeArguments saidByOne(const Signature& callee, const std::vector<std::string>& alone) const;
        // With `ofTypeArguments`, that of a `K<Dog>` and a `K<Cat>` is `K<Animal>`,
        // which a `new K<>(...)` can be. "" when there is none.
        std::string sharedType(const std::string& left, const std::string& right, bool ofTypeArguments) const;
        // `types` with what a `new K<>(...)` is before anything says more: "K<>".
        std::vector<std::string> withOpenDiamonds(const Arguments& arguments, std::vector<std::string> types) const;
        // What the constructors make that fit the arguments best; several when they tie.
        std::vector<std::string> typesMadeByBest(const ast::NewNode& created,
                                                 const runtimeTypes::klass::ClassDefinition& classDef) const;
        static std::unordered_set<std::string> openTypeParametersOf(
            const runtimeTypes::klass::ClassDefinition& classDef,
            const std::unordered_map<std::string, std::string>& typeArguments);
        std::string inferVariableClassName(ast::VariableNode* varNode) const;
        std::string inferFunctionCallClassName(ast::FunctionCallNode* funcCall) const;
        std::string inferIndexAccessClassName(ast::nodes::expressions::IndexAccessNode* indexAccess) const;
        std::string inferMemberAccessClassName(ast::MemberAccessNode* memberAccess) const;
        std::string inferMethodCallClassName(ast::MethodCallNode* methodCall) const;

        // Shared operator-overloading detection used by both type and className
        // inference. Sets outLeftClassName to the boxed receiver class when
        // overloading applies; returns false when the expression evaluates as
        // a primitive binary operation.
        bool tryBinaryOperatorOverload(
            ast::BinaryOpNode* binOp,
            value::ValueType leftType,
            value::ValueType rightType,
            std::string& outLeftClassName) const;

        // Per-operator-category helpers for inferBinaryOperationType
        value::ValueType inferArithmeticBinaryType(
            token::TokenType op,
            value::ValueType leftType,
            value::ValueType rightType) const;
        value::ValueType inferBitwiseBinaryType(
            token::TokenType op,
            value::ValueType leftType,
            value::ValueType rightType) const;

        // The function metadata of a method that has no overloads; nullptr
        // for an overloaded one. The metadata's name "Cls::m" stands for the
        // overload registered last, so a call had that one's return type.
        const bytecode::BytecodeProgram::FunctionMetadata* findInstanceMethodMetadata(
            const std::string& className,
            ast::MethodCallNode* methodCall) const;

        // Resolves the receiver class name for instance/static MethodCallNode
        // inference. Handles `this` explicitly because parser represents it as
        // a normal VariableNode, while type inference needs the current class.
        std::string resolveMethodCallReceiverClassName(ast::MethodCallNode* methodCall) const;

        static std::string withNull(std::string type, bool isNullable);
        // The type of what array literals hold, at any depth and as they would
        // name it alone: {"Dog[][]"} for `[[], [dog]]`.
        std::set<std::string> typesInLiterals(const std::vector<ast::nodes::expressions::ArrayLiteralNode*>& literals,
                                              const std::string& dimensions = "[]") const;
        // What `literals` of the type `type` say for a parameter `T[]` or `T[][]`.
        std::string typeSaidByLiterals(const std::vector<ast::nodes::expressions::ArrayLiteralNode*>& literals,
                                       const std::string& type, bool mayStayOpen) const;
        // The type of array literals that may be built with boxes: "Int[]" for
        // "int[]", "Int?[]" when one holds a null, "" when all are empty.
        static std::string typeAsBoxes(const std::vector<ast::nodes::expressions::ArrayLiteralNode*>& literals,
                                       const std::string& type);

        // The one of several `bounds` with the method whose overload the call chooses.
        std::string boundOfCall(const std::vector<std::string>& bounds, const ast::MethodCallNode& call) const;
        // The methods the call can mean on a value of type `bound`.
        std::vector<DeclaredMember> methodsOfBound(const std::string& bound, const ast::MethodCallNode& call) const;

        // The names of the type parameters a class or interface declares.
        std::vector<std::string> typeParametersOf(const std::string& typeName) const;
        static bool mentionsAny(const std::string& typeName, const std::vector<std::string>& names);

        // The method a call runs, as the class or interface of the receiver
        // declares it; and what the call returns, "" when that is not known.
        std::optional<DeclaredMember> calledMethod(ast::MethodCallNode* methodCall, const std::string& receiver) const;
        static DeclaredMember declaredMethod(const runtimeTypes::klass::MethodDefinition& method, std::string owner);
        // The same as calledMethod for an interface receiver only.
        std::optional<DeclaredMember> calledInterfaceMethod(const ast::MethodCallNode& methodCall,
                                                            const std::string& receiver) const;
        std::string methodCallReturnType(ast::MethodCallNode* methodCall) const;
        // What a function or method call calls, and "" or the receiver's type.
        struct Callee
        {
            DeclaredMember member;
            std::string receiver;
            ast::FunctionCallNode* function = nullptr;  // one of the two
            ast::MethodCallNode* method = nullptr;
        };
        std::optional<Callee> calleeOf(ast::ASTNode* call) const;
        static DeclaredMember declaredFunction(const bytecode::BytecodeProgram::FunctionMetadata& function);

        // The class prefix of a method's metadata name ("Bx::get/..." -> "Bx").
        static std::string metadataOwnerClassName(const bytecode::BytecodeProgram::FunctionMetadata* metadata);
        // Classes, interfaces, primitives and type parameters in scope.
        bool namesOnlyKnownTypes(const std::string& typeName) const;
        struct InterfaceMethod
        {
            std::shared_ptr<runtimeTypes::klass::InterfaceDefinition> owner;
            const runtimeTypes::klass::MethodSignature* signature;
        };
        InterfaceMethod findInterfaceMethod(const std::string& receiver, const std::string& methodName,
                                            size_t argCount) const;
        // A parameter of that method seen through the receiver; "" when it is
        // not known.
        std::string interfaceParameterType(const InterfaceMethod& method, const std::string& receiver,
                                           const ::types::UnifiedTypePtr& declared,
                                           const std::vector<std::string>& typeArguments) const;
        // The interface `receiver` names, then every interface it extends
        // (each once), in the order a method is looked up. Empty when
        // `receiver` is not an interface.
        std::vector<std::shared_ptr<runtimeTypes::klass::InterfaceDefinition>> interfaceHierarchy(
            const std::string& receiver) const;

        std::shared_ptr<runtimeTypes::klass::MethodDefinition> resolveEnvironmentMethodCall(
            ast::MethodCallNode* methodCall) const;
        std::shared_ptr<runtimeTypes::klass::MethodDefinition> chooseMethod(ast::MethodCallNode* methodCall,
                                                                            const std::string& receiverType) const;

        // Whether the class has or inherits several methods of that name,
        // static ones and others together: they share the metadata's name.
        bool isOverloadedMethod(const std::shared_ptr<runtimeTypes::klass::ClassDefinition>& classDef,
                                const std::string& methodName) const;

        static value::ValueType valueTypeOfName(const std::string& typeName);

        // Per-node-kind className helpers for inferExpressionClassName
        std::string inferArrayCreationClassName(
            ast::nodes::expressions::ArrayCreationNode* arrCreate) const;
        std::string inferArrayLiteralClassName(
            ast::nodes::expressions::ArrayLiteralNode* arrayLit) const;
        std::string inferBinaryOpClassName(ast::BinaryOpNode* binOp) const;
        std::string inferAwaitClassName(
            ast::nodes::expressions::AwaitExpression* awaitExpr) const;
        std::string inferTernaryClassName(ast::nodes::expressions::TernaryExpNode* ternary) const;

        // Per-node-kind nullable helpers for inferExpressionNullable
        bool inferVariableNullable(ast::VariableNode* varNode) const;
        // MYT-608: inside a method, whether a bare name reading a field of the
        // current class (own or inherited) was declared `?`; nullopt when the
        // name is no such field.
        std::optional<bool> currentClassFieldNullable(const std::string& name) const;
        // Of a function or a method call.
        bool inferCallNullable(ast::ASTNode* call) const;
        bool inferMethodCallNullable(ast::MethodCallNode* methodCall) const;
        // `id(null)`: a null passed for the type parameter that is the result.
        static bool givesBackNull(const DeclaredMember& callee,
                                  const std::vector<std::unique_ptr<ast::ASTNode>>& arguments);
        bool inferMemberAccessNullable(ast::MemberAccessNode* memberAccess) const;
        bool inferFunctionCallNullable(ast::FunctionCallNode* funcCall) const;
        // The parts of isKnownNonNull: whether the declared type of a variable,
        // a field, a call or an awaited promise says so.
        bool inferKnownNonNull(ast::ASTNode* node) const;
        bool isDeclaredNonNull(ast::ASTNode* node) const;
        std::optional<DeclaredMember> declaredMemberOf(ast::ASTNode* node) const;
        // MYT-735: a cast changes the class of a value, not whether it is null.
        bool inferCastNullable(ast::CastExpression* castExpr) const;
        // MYT-735: null in either branch, each under what the condition checked.
        bool inferTernaryNullable(ast::nodes::expressions::TernaryExpNode* ternary) const;
        ConditionalType::Result inferConditional(ast::nodes::expressions::TernaryExpNode* ternary) const;
        // The branch taken when the condition is true, or false.
        ConditionalType::Branch conditionalBranch(ast::nodes::expressions::TernaryExpNode* ternary, bool holds) const;
        // For a conditional that is compiled: a nested one is what it was then.
        bool branchMayBeNull(ast::nodes::expressions::TernaryExpNode* ternary, bool holds) const;

        // MYT-727: a member of type `T` may be null on a `Holder<Apple?>`:
        // the `?` of its type as the caller sees it, only the outer one.
        bool memberTypeNullable(const DeclaredMember& member, const std::string& receiverType,
                                const std::vector<std::string>& typeArguments = {}) const;
        bool fieldNullable(const std::shared_ptr<runtimeTypes::klass::ClassDefinition>& classDef,
                           const std::string& receiverType, const std::string& fieldName) const;
        // `await p`: null when the promise is, or when it is a Promise<X?>.
        bool awaitedValueNullable(ast::ASTNode* promise) const;

        // classMethodSignature's results, by method definition (a null entry:
        // untyped record).
        mutable std::unordered_map<const runtimeTypes::klass::MethodDefinition*,
                                   std::unique_ptr<bytecode::BytecodeProgram::FunctionMetadata>> classMethodSignatures;
        mutable LibraryFunctionSignatures librarySignatures;

        // The kept answer about `node`, else what `infer` gives, which is kept.
        template <typename Answer, typename Infer>
        Answer answerOnce(const ast::ASTNode* node, std::optional<Answer> Answers::* kept, Infer infer) const
        {
            const InferenceScope scope(*this);
            if (const auto known = answerMemo.find(node); known != answerMemo.end() && known->second.*kept)
            {
                return *(known->second.*kept);
            }
            Answer answer = infer();
            answerMemo[node].*kept = answer;
            return answer;
        }

        // The same about a conditional (ConditionalScope).
        template <typename Answer, typename Infer>
        Answer answerConditional(const ast::ASTNode* conditional, std::optional<Answer> Answers::* kept,
                                 Infer infer) const
        {
            return answerOnce(conditional, kept, [&]() -> Answer {
                const bool isCompiled = resolvedTypes && resolvedTypes->contains(conditional);
                if (!nestedConditionals || !nullNarrowingTracker || isCompiled)
                {
                    return infer();
                }
                NestedConditional& nested = (*nestedConditionals)[conditional];
                if (!nested.state.hasSameFacts(nullNarrowingTracker->state()))
                {
                    nested = {nullNarrowingTracker->state(), {}};
                }
                if (!(nested.answers.*kept))
                {
                    const Answer answer = infer();
                    nested.answers.*kept = answer;
                }
                return *(nested.answers.*kept);
            });
        }

        bool keepsInferences() const { return inferenceDepth > 0 || chainOpen; }
        void forgetInferences() const
        {
            typeMemo.clear();
            classNameMemo.clear();
            answerMemo.clear();
            inferencesOfStates.clear();
            flowMemo.clear();
        }

        mutable int inferenceDepth = 0;
        mutable bool chainOpen = false;
        mutable std::unordered_map<const ast::ASTNode*, value::ValueType> typeMemo;
        mutable std::unordered_map<const ast::ASTNode*, std::string> classNameMemo;
        mutable std::unordered_map<const ast::ASTNode*, Answers> answerMemo;
        // The same for the states that SeparateInferenceScope has left.
        mutable std::unordered_map<NullFlowState, Inferences, NullFlowState::HashOfFacts, NullFlowState::SameFacts>
            inferencesOfStates;
        mutable NullFlowMemo flowMemo;
        mutable NestedConditionals* nestedConditionals = nullptr;  // null: no conditional compiles
    };
}
