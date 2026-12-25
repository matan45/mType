#include "BuiltinNatives.hpp"
#include "../../../value/HashUtils.hpp"
#include "../../../constants/CallConstants.hpp"
#include <cstddef>
#include <cstdint>
#include "ValuePrinter.hpp"
#include "../NativeBinder.hpp"
#include "../../NativeContext.hpp"
#include "../../../value/ObjectInstance.hpp"
#include "../../../value/ValueObject.hpp"
#include "../../../value/AsyncPromiseValue.hpp"
#include "../../../value/PromiseValue.hpp"
#include "../../../value/ValueShim.hpp"
#include "../../../errors/RuntimeException.hpp"
#include "../../../runtime/EventLoop.hpp"
#include "../../../vm/runtime/VirtualMachine.hpp"
#include "../../../vm/runtime/VmToStringInvoker.hpp"
#include "../../../vm/runtime/utils/ErrorLocationHelper.hpp"
#include "../../../vm/runtime/utils/NativeObjectMethods.hpp"
#include "../../../vm/runtime/utils/PromiseObjectMethods.hpp"
#include "../../../vm/runtime/utils/SameClassEquality.hpp"
#include <optional>
#include <cmath>
#include <algorithm>
#include <cctype>
#include <functional>
#include <iostream>
#include <memory>
#include <random>
#include <string>

namespace environment::registry::builtin
{
    using ::value::Value;
    using ::vm::runtime::utils::ErrorLocationHelper;

    // ---- Math (single-arg numeric → double) -----------------------------
    static double sqrt_fn(double x) { return std::sqrt(x); }
    static double sin_fn(double x)  { return std::sin(x); }
    static double cos_fn(double x)  { return std::cos(x); }
    static double tan_fn(double x)  { return std::tan(x); }
    static double asin_fn(double x) { return std::asin(x); }
    static double acos_fn(double x) { return std::acos(x); }
    static double atan_fn(double x) { return std::atan(x); }

    // ---- Math (two-arg numeric) -----------------------------------------
    static double atan2_fn(double y, double x) { return std::atan2(y, x); }

    // ---- Random ----------------------------------------------------------
    // MYT-629: one generator per thread, shared by every interpreter on it,
    // by design. It is seeded from random_device and scripts cannot seed it
    // (a seeded sequence is `new Random(seed)`, lib/math/Random.mt), so no
    // script can observe the sharing.
    static std::mt19937_64& randomEngine()
    {
        thread_local std::mt19937_64 engine{ std::random_device{}() };
        return engine;
    }

    // The generators of Random.nextInt(min, max) and Random.nextFloat(min, max).
    static void requireRange(const ::environment::NativeContext& ctx, const char* method, bool isRange)
    {
        if (!isRange)
        {
            ErrorLocationHelper::throwUserException(ctx.env, "IllegalArgumentException",
                                                    std::string(method) + ": max must be greater than min");
        }
    }

    static int64_t randomNextInt_fn(::environment::NativeContext& ctx, int64_t min, int64_t max)
    {
        requireRange(ctx, "Random.nextInt", min < max);

        std::uniform_int_distribution<int64_t> distribution(min, max - 1);
        return distribution(randomEngine());
    }

    static double randomNextFloat_fn(::environment::NativeContext& ctx, double min, double max)
    {
        requireRange(ctx, "Random.nextFloat", min < max);

        std::uniform_real_distribution<double> distribution(min, max);
        return distribution(randomEngine());
    }

    // ---- String operations ----------------------------------------------
    static int64_t strLength_fn(const std::string& s)
    {
        return static_cast<int64_t>(s.length());
    }

    // MYT-576: lexicographic order by unsigned byte, as std::string::compare
    // (char_traits<char> compares as unsigned char): -1, 0 or 1. String.compareTo
    // is built on it; `<` / `>` reject string operands (MT-E5005).
    static int64_t compareStrings_fn(const std::string& a, const std::string& b)
    {
        const int c = a.compare(b);
        return c < 0 ? -1 : (c > 0 ? 1 : 0);
    }

    static std::string toUpperCase_fn(std::string s)
    {
        std::transform(s.begin(), s.end(), s.begin(),
                       [](unsigned char c) { return std::toupper(c); });
        return s;
    }

    static std::string toLowerCase_fn(std::string s)
    {
        std::transform(s.begin(), s.end(), s.begin(),
                       [](unsigned char c) { return std::tolower(c); });
        return s;
    }

    static int64_t indexOf_fn(const std::string& haystack, const std::string& needle)
    {
        size_t pos = haystack.find(needle);
        if (pos == std::string::npos) return -1;
        return static_cast<int64_t>(pos);
    }

    static std::string substring_fn(::environment::NativeContext& ctx, const std::string& str,
                                    int64_t startIndex, int64_t length)
    {
        const auto refuse = [&ctx](const char* exceptionClass, const char* message) {
            ErrorLocationHelper::throwUserException(ctx.env, exceptionClass, message);
        };
        if (startIndex < 0) refuse("IndexOutOfBoundsException", "substring: startIndex cannot be negative");
        if (length < 0) refuse("IllegalArgumentException", "substring: length cannot be negative");

        const size_t strLen = str.length();
        if (static_cast<size_t>(startIndex) > strLen)
            refuse("IndexOutOfBoundsException", "substring: startIndex out of bounds");

        size_t actualLength = static_cast<size_t>(length);
        if (static_cast<size_t>(startIndex) + actualLength > strLen)
            actualLength = strLen - static_cast<size_t>(startIndex);

        return str.substr(static_cast<size_t>(startIndex), actualLength);
    }

    // ---- Misc (any-Value dispatch) --------------------------------------
    static Value parsePrimitive_fn(const Value& arg)
    {
        if (value::isString(arg))         return value::asString(arg);
        if (value::isInternedString(arg)) return value::asInternedString(arg).getString();
        if (value::isInt(arg))            return std::to_string(value::asInt(arg));
        if (value::isFloat(arg))
        {
            std::string str = std::to_string(value::asFloat(arg));
            str.erase(str.find_last_not_of('0') + 1, std::string::npos);
            if (!str.empty() && str.back() == '.') str += '0';
            return str;
        }
        if (value::isBool(arg))    return value::asBool(arg) ? std::string("true") : std::string("false");
        if (value::isVoid(arg))    return std::string("void");
        if (value::isNullType(arg)) return std::string("null");
        return std::string("unknown");
    }

    // ---- hashCode(x) ---------------------------------------------------
    // MYT-614: a box (Int/Float/Bool/String) hashes as the primitive it
    // wraps, in every form it arrives in. The compiler unboxes a statically
    // typed Int/Float/Bool argument, but a box reached through a type
    // parameter, and every boxed String, arrives as a value object. Those
    // hashed to 0, so ArrayList<Int>.hashCode() ignored its contents. The
    // temporary `this` of a value-class method and the JSON wrapper are box
    // objects.
    static int64_t hashValue(const Value& arg, int depth, vm::runtime::VirtualMachine* vm);

    constexpr int MAX_VALUE_HASH_DEPTH = 10;

    // MYT-620 / MYT-621: whether hashCode() called on an object of this class
    // runs a method the class (or an ancestor other than Object) declares.
    static bool declaresHashCode(const runtimeTypes::klass::ClassDefinition* classDef)
    {
        for (auto current = classDef; current; current = current->getParentClass().get())
        {
            if (current->findInstanceMethod("hashCode", 0))
            {
                return current->getName() != "Object";
            }
        }
        return false;
    }

    // The objects whose declared hashCode() this native is running. A
    // hashCode() written in terms of `hashCode(this)` would otherwise call
    // itself without end: the inner call gets the content hash. (Such a
    // method then answers differently when called directly, where it runs
    // once more around the native; equal objects still hash alike either
    // way. Hash the fields instead.)
    static thread_local std::vector<const void*> declaredHashesInProgress;

    // MYT-620 / MYT-621: the hash an object's declared hashCode() gives, or
    // nullopt when it declares none. The native hashed every object by its
    // fields, so a list, set or map of objects with a hand-written hashCode()
    // had a hashCode() that ignored it: equal elements (by their equals) could
    // give unequal collections' hash codes.
    static std::optional<int64_t> declaredHashCode(const Value& receiver,
                                                   const runtimeTypes::klass::ClassDefinition* classDef,
                                                   const void* identity,
                                                   vm::runtime::VirtualMachine* vm)
    {
        if (!vm || !declaresHashCode(classDef))
        {
            return std::nullopt;
        }
        auto& running = declaredHashesInProgress;
        if (std::find(running.begin(), running.end(), identity) != running.end())
        {
            return std::nullopt;
        }
        struct Running
        {
            std::vector<const void*>& list;
            Running(std::vector<const void*>& l, const void* id) : list(l) { list.push_back(id); }
            ~Running() { list.pop_back(); }
        } guard(running, identity);
        const Value result = vm->callMethodFromJit(receiver, "hashCode", {});
        if (!value::isInt(result))
        {
            return std::nullopt;
        }
        return value::asInt(result);
    }

    // The wrapped primitive (field 0) of a box in either form; null for
    // anything else.
    static const Value* boxedPrimitivePayload(const Value& v) noexcept
    {
        return value::ValueObject::boxedPayload(v);  // shared with default equals (MYT-621)
    }

    // A value object that is not a box: by class name and fields, which is
    // how ValueObject::equals compares.
    static int64_t valueObjectHash(const value::ValueObject& obj, int depth, vm::runtime::VirtualMachine* vm)
    {
        uint64_t h = static_cast<uint64_t>(::value::hashutils::stringHash(obj.getClassName()));
        if (depth < MAX_VALUE_HASH_DEPTH)
        {
            for (const Value& field : obj.getFields())
                h = h * 31u + static_cast<uint64_t>(hashValue(field, depth + 1, vm));
        }
        return static_cast<int64_t>(h & 0x7FFFFFFFULL);
    }

    static int64_t hashValue(const Value& arg, int depth, vm::runtime::VirtualMachine* vm)
    {
        // MYT-317: SSO-aware. asStringView folds STRING_INLINE alongside
        // heap STD_STRING / INTERNED_STRING into one hash branch — critical
        // so equal-content strings hash identically across representations.
        if (value::isAnyString(arg))
            return ::value::hashutils::stringHash(value::asStringView(arg));
        if (value::isInt(arg))
            return ::value::hashutils::intHash(value::asInt(arg));
        if (value::isFloat(arg))
            return ::value::hashutils::floatHash(value::asFloat(arg));
        if (value::isBool(arg))
            return ::value::hashutils::boolHash(value::asBool(arg));
        if (const Value* payload = boxedPrimitivePayload(arg))
        {
            // The payload is a primitive, so this is one of the branches above:
            // the same computation as Int.hashCode() { return hashCode(this.value); }.
            return depth < MAX_VALUE_HASH_DEPTH ? hashValue(*payload, depth + 1, vm) : 0;
        }
        if (value::isValueObject(arg))
        {
            const auto& obj = value::asValueObject(arg);
            if (!obj) return 0;
            if (auto declared = declaredHashCode(arg, obj->getClassDefinition().get(), obj.get(), vm))
                return *declared;
            return valueObjectHash(*obj, depth, vm);
        }
        if (value::isAnyObject(arg))
        {
            const auto* obj = value::asObjectInstanceRaw(arg);
            if (!obj) return 0;
            if (auto declared = declaredHashCode(arg, obj->getClassDefinition().get(), obj, vm))
                return *declared;
            return ::value::hashutils::stringHash(obj->getContentHash());
        }
        if (value::isAnyPromise(arg))
            return vm::runtime::utils::PromiseObjectMethods::hash(arg);  // MYT-724
        return 0;
    }

    static Value hashCode_fn(::environment::NativeContext& ctx, std::span<const Value> args)
    {
        if (args.size() != 1)
        {
            throw errors::RuntimeException("hashCode: expected 1 argument(s)");
        }
        return Value(hashValue(args[0], 0, ctx.vm.get()));
    }

    // MYT-630 (item 2): `hashCode(this)` inside a class's own hashCode()
    // compiles to this: the object's hash as if its class declared no
    // hashCode() (its fields' hash; a field's own hashCode() still counts).
    // The plain native would run that method again, and its guard answered
    // the inner call the same way, so `x.hashCode()` and `hashCode(x)` could
    // differ by one more round of the method.
    static Value defaultHashCode_fn(::environment::NativeContext& ctx, std::span<const Value> args)
    {
        if (args.size() != 1)
        {
            throw errors::RuntimeException("hashCode: expected 1 argument(s)");
        }
        const Value& arg = args[0];
        vm::runtime::VirtualMachine* vm = ctx.vm.get();
        if (!boxedPrimitivePayload(arg))
        {
            if (value::isValueObject(arg))
            {
                const auto& obj = value::asValueObject(arg);
                return Value(obj ? valueObjectHash(*obj, 0, vm) : int64_t{0});
            }
            if (value::isAnyObject(arg))
            {
                const auto* obj = value::asObjectInstanceRaw(arg);
                return Value(obj ? ::value::hashutils::stringHash(obj->getContentHash()) : int64_t{0});
            }
        }
        return Value(hashValue(arg, 0, vm));
    }

    // MYT-726: Object's default equals, ignoring one the class declares.
    static Value defaultEquals_fn(::environment::NativeContext&, std::span<const Value> args)
    {
        const auto* self = args.size() == 2 && value::isAnyObject(args[0]) ? value::asObjectInstanceRaw(args[0]) : nullptr;
        if (!self)
        {
            throw errors::RuntimeException("__defaultEquals: expected an object and the value to compare it with");
        }
        return Value(vm::runtime::utils::NativeObjectMethods::defaultEquals(*self, args.subspan(1)));
    }

    static Value sameClass_fn(::environment::NativeContext&, std::span<const Value> args)
    {
        return Value(args.size() == 2 && vm::runtime::utils::SameClassEquality::sameClass(args[0], args[1]));
    }

    static Value delay_fn(::environment::NativeContext& ctx,
                          std::span<const Value> args)
    {
        if (args.size() != 1)
        {
            throw errors::RuntimeException("delay: expected 1 argument(s)");
        }
        if (!value::isInt(args[0]))
        {
            throw errors::RuntimeException("delay: ms argument must be int");
        }
        if (!ctx.vm)
        {
            throw errors::RuntimeException("delay: VM context is not available");
        }

        auto promise = std::make_shared<value::AsyncPromiseValue>();
        int delayMs = static_cast<int>(value::asInt(args[0]));
        auto* eventLoop = ctx.vm->ensureEventLoop();
        eventLoop->scheduleDelayedTask([promise]() -> value::Value
        {
            if (promise->isPending())
            {
                promise->resolve(std::monostate{});
            }
            return std::monostate{};
        }, delayMs);

        return std::static_pointer_cast<value::PromiseValue>(promise);
    }

    static std::string exceptionTypeName(const Value& exceptionValue)
    {
        if (value::isAnyObject(exceptionValue))
        {
            if (auto* obj = value::asObjectInstanceRaw(exceptionValue))
            {
                return obj->getTypeName();
            }
        }
        return "RuntimeException";
    }

    static std::string exceptionMessage(const Value& exceptionValue)
    {
        if (value::isAnyObject(exceptionValue))
        {
            if (auto* obj = value::asObjectInstanceRaw(exceptionValue))
            {
                try
                {
                    Value message = obj->getFieldValue("message");
                    if (value::isString(message)) return value::asString(message);
                    if (value::isInternedString(message)) return value::asInternedString(message).getString();
                }
                catch (...)
                {
                }
            }
        }
        return "delayed rejection";
    }

    static Value delayReject_fn(::environment::NativeContext& ctx,
                                std::span<const Value> args)
    {
        if (args.size() != 2)
        {
            throw errors::RuntimeException("delayReject: expected 2 argument(s)");
        }
        if (!value::isInt(args[0]))
        {
            throw errors::RuntimeException("delayReject: ms argument must be int");
        }
        if (!ctx.vm)
        {
            throw errors::RuntimeException("delayReject: VM context is not available");
        }

        auto promise = std::make_shared<value::AsyncPromiseValue>();
        int delayMs = static_cast<int>(value::asInt(args[0]));
        Value exceptionValue = args[1];
        std::string typeName = exceptionTypeName(exceptionValue);
        std::string message = exceptionMessage(exceptionValue);

        auto* eventLoop = ctx.vm->ensureEventLoop();
        eventLoop->scheduleDelayedTask([promise, exceptionValue, typeName, message]() -> value::Value
        {
            if (promise->isPending())
            {
                promise->rejectWithException(exceptionValue, typeName, message);
            }
            return std::monostate{};
        }, delayMs);

        return std::static_pointer_cast<value::PromiseValue>(promise);
    }

    void registerAll(NativeRegistry& registry, MethodCallHandler printHandler)
    {
        // Print is variadic — register a raw-form delegate manually since the
        // binder's auto-unpack only supports fixed arity.
        {
            auto printer = std::make_shared<ValuePrinter>(printHandler);
            auto* userData = new std::shared_ptr<ValuePrinter>(std::move(printer));
            auto thunk = [](void* userData,
                            ::environment::NativeContext& ctx,
                            std::span<const Value> args) -> Value
            {
                auto& p = *static_cast<std::shared_ptr<ValuePrinter>*>(userData);
                // MYT-612: an object prints its declared toString().
                std::optional<vm::runtime::VmToStringInvoker> invoker;
                if (ctx.vm) invoker.emplace(*ctx.vm);
                for (const auto& arg : args) p->print(arg, std::cout, invoker ? &*invoker : nullptr);
                std::cout << std::endl;
                return std::monostate{};
            };
            registry.registerNativeFunction("print", NativeDelegate{ userData, thunk });
        }

        // Misc — accept any Value, dispatch internally.
        registry.registerNativeFunction("parsePrimitive", NativeBinder::bind("parsePrimitive", &parsePrimitive_fn));
        registry.registerNativeFunction("hashCode",       NativeBinder::bind(&hashCode_fn));
        registry.registerNativeFunction(::constants::call::VALUE_HASH_NATIVE, NativeBinder::bind(&hashCode_fn));
        registry.registerNativeFunction(::constants::call::DEFAULT_HASH_CODE_NATIVE,
                                        NativeBinder::bind(&defaultHashCode_fn));  // MYT-630
        registry.registerNativeFunction(::constants::call::DEFAULT_EQUALS_NATIVE,
                                        NativeBinder::bind(&defaultEquals_fn));  // MYT-726
        registry.registerNativeFunction(::constants::call::SAME_CLASS_NATIVE, NativeBinder::bind(&sameClass_fn));
        registry.registerNativeFunction("strLength",      NativeBinder::bind("strLength",      &strLength_fn));
        registry.registerNativeFunction("compareStrings", NativeBinder::bind("compareStrings", &compareStrings_fn));

        // Math.
        registry.registerNativeFunction("sqrt",  NativeBinder::bind("sqrt",  &sqrt_fn));
        registry.registerNativeFunction("sin",   NativeBinder::bind("sin",   &sin_fn));
        registry.registerNativeFunction("cos",   NativeBinder::bind("cos",   &cos_fn));
        registry.registerNativeFunction("tan",   NativeBinder::bind("tan",   &tan_fn));
        registry.registerNativeFunction("asin",  NativeBinder::bind("asin",  &asin_fn));
        registry.registerNativeFunction("acos",  NativeBinder::bind("acos",  &acos_fn));
        registry.registerNativeFunction("atan",  NativeBinder::bind("atan",  &atan_fn));
        registry.registerNativeFunction("atan2", NativeBinder::bind("atan2", &atan2_fn));
        registry.registerNativeFunction("__random_nextInt", NativeBinder::bind("__random_nextInt", &randomNextInt_fn));
        registry.registerNativeFunction("__random_nextFloat", NativeBinder::bind("__random_nextFloat", &randomNextFloat_fn));

        // String manipulation.
        registry.registerNativeFunction("substring",   NativeBinder::bind("substring",   &substring_fn));
        registry.registerNativeFunction("toUpperCase", NativeBinder::bind("toUpperCase", &toUpperCase_fn));
        registry.registerNativeFunction("toLowerCase", NativeBinder::bind("toLowerCase", &toLowerCase_fn));
        registry.registerNativeFunction("indexOf",     NativeBinder::bind("indexOf",     &indexOf_fn));

        // Async timing. delay() returns a pending Promise<void> that the event
        // loop resolves after the requested delay; delayReject() returns a
        // pending Promise<void> that rejects with the supplied exception after
        // the delay. Building blocks for cooperative sleep / timeout patterns;
        // also make the executeAwait suspend branch (both resolve and reject
        // sub-paths) reachable from script code.
        registry.registerNativeFunction("delay",       NativeBinder::bind(&delay_fn));
        registry.registerNativeFunction("delayReject", NativeBinder::bind(&delayReject_fn));
    }
}
