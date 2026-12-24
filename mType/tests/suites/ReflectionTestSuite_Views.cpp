#include "ReflectionTestSuite.hpp"
#include <cstdint>
#include <span>
#include <stdexcept>
#include <string>
#include <vector>
#include "../../environment/Environment.hpp"
#include "../../environment/NativeContext.hpp"
#include "../../constants/StdlibContract.hpp"
#include "../../environment/registry/NativeRegistry.hpp"
#include "../../reflection/core/ReflectionContext.hpp"
#include "../../reflection/core/TypeMirrorFactory.hpp"
#include "../../services/ScriptInterpreter.hpp"
#include "../../value/ObjectInstance.hpp"
#include "../../value/ValueShim.hpp"

// MYT-558: closed-generic member views. A member looked up through Box<Int>
// is declared by Box<Int> and reports Int for T; one inherited through
// `Sub extends Base<String>` is declared by Base<String>; invoke and
// Field.set check the substituted types. Every test runs with and without
// the JIT.
namespace tests::testSuite
{
    using namespace testFramework;

    namespace
    {
        const std::string kHost = "mType/tests/testFiles/reflection/host/";

        void check(bool ok, const std::string& message)
        {
            if (!ok) throw std::runtime_error(message);
        }

        // The reflection id of the mirror a Mirror-twin native returns for `id`.
        int64_t mirrorIdOf(services::ScriptInterpreter& interp, const std::string& name, int64_t id)
        {
            auto env = interp.getEnvironment();
            const auto fn = env->getNativeRegistry()->findNativeFunction(name);
            check(static_cast<bool>(fn), name + " is not registered");
            environment::NativeContext ctx{ env, interp.getVM() };
            std::vector<value::Value> args{ value::Value(id) };
            const value::Value mirror = fn(ctx, std::span<const value::Value>(args.data(), args.size()));
            check(value::isObject(mirror), name + " did not return a mirror");
            return value::asInt(
                value::asObjectInstanceRaw(mirror)->getFieldValue(constants::stdlib::reflect::NATIVE_HANDLE));
        }

        bool isStale(reflection::ReflectionContext& context, int64_t fieldId)
        {
            try
            {
                return context.getFieldInfo(fieldId) == nullptr;
            }
            catch (const std::exception&)
            {
                return true;  // the defined stale-handle error
            }
        }

        // Removing a type-argument class drops the views it names, and only
        // those; a method type parameter reached through a view survives.
        void checkTypeArgumentUnload(services::ScriptInterpreter& interp)
        {
            interp.parseAndRegisterClasses(kHost + "closedViewUnload.mt");
            auto env = interp.getEnvironment();
            auto& context = reflection::ReflectionContext::of(*env);
            const int64_t closed = reflection::TypeMirrorFactory::forName(context, env, "Box<Foo>");
            const int64_t open = reflection::TypeMirrorFactory::forName(context, env, "Box");
            const int64_t viewField = context.fieldMirror(env, closed, "value", false);
            const int64_t openField = context.fieldMirror(env, open, "value", false);
            check(viewField != openField, "MYT-558: Box<Foo> and Box should have distinct field mirrors");
            const int64_t pick = context.methodMirror(env, closed, "pick", 1, false);
            const int64_t typeVariable = mirrorIdOf(interp, "__reflect_getMethodReturnTypeMirror", pick);

            check(env->removeClass("Foo"), "the host could not remove Foo");

            check(isStale(context, viewField), "MYT-558: Box<Foo>'s field mirror should go with Foo");
            check(!isStale(context, openField), "MYT-558: the open Box's field mirror should stay");
            const auto bounds = reflection::TypeMirrorFactory::boundsOf(context, typeVariable, env);
            check(bounds.size() == 1, "MYT-558: U should keep its one (Object) bound after the view went away");
        }
    }

    void ReflectionTestSuite::setupMyt558Tests()
    {
        // === MYT-558: substituted member types (AC1, AC2) ===
        addOutputVerificationTest("MYT-558 Closed Generic Field Type", passPath + "closedGenericFieldType.mt");
        addMtcRoundTripTest("MYT-558 Closed Generic Field Type (.mtc)", passPath + "closedGenericFieldType.mt");
        addOutputVerificationTest("MYT-558 Closed Generic Method Types", passPath + "closedGenericMethodTypes.mt");
        addOutputVerificationTest("MYT-558 Closed Interface View", passPath + "closedInterfaceView.mt");

        // === MYT-558: declaring views and inheritance (AC3) ===
        addOutputVerificationTest("MYT-558 Closed Generic Inherited Member",
                                  passPath + "closedGenericInheritedMember.mt");
        addMtcRoundTripTest("MYT-558 Closed Generic Inherited Member (.mtc)",
                            passPath + "closedGenericInheritedMember.mt");

        addOutputVerificationTest("MYT-742 Members Of A Class With 100 Ancestors",
                                  passPath + "deepInheritance.mt");
        addMtcRoundTripTest("MYT-742 Members Of A Class With 100 Ancestors (.mtc)",
                            passPath + "deepInheritance.mt");

        // === MYT-558: identity (AC4) ===
        addOutputVerificationTest("MYT-558 Closed Vs Open Members Distinct",
                                  passPath + "closedVsOpenMembersDistinct.mt");
        addInterpreterCallbackTest("MYT-558 Views Go With Their Type Argument", "", checkTypeArgumentUnload);

        // === MYT-558: substituted checks (AC5) and JIT / OSR parity (AC6) ===
        addOutputVerificationTest("MYT-558 Closed Generic Set And Invoke", passPath + "closedGenericSetAndInvoke.mt");
        addOutputVerificationTest("MYT-558 Closed Generic Views Hot Loop", passPath + "closedGenericViewsHotLoop.mt");
        addTestFromFile("MYT-558 Closed Generic Invoke Type Check", errorPath + "closedGenericInvokeTypeCheck.mt",
                        TestType::ERROR_EXPECTED, "Argument 1 of Box<Int>.set(Int): expected Int, got String");
    }

    void ReflectionTestSuite::setupMyt656Tests()
    {
        // === MYT-656: getGenericSuperclass / getGenericInterfaces (the parity corpus covers .mtcLib) ===
        addOutputVerificationTest("MYT-656 Generic Superclass", passPath + "myt656GenericSuperclass.mt");
        addMtcRoundTripTest("MYT-656 Generic Superclass (.mtc)", passPath + "myt656GenericSuperclass.mt");
        addOutputVerificationTest("MYT-656 Generic Interfaces", passPath + "myt656GenericInterfaces.mt");
        addMtcRoundTripTest("MYT-656 Generic Interfaces (.mtc)", passPath + "myt656GenericInterfaces.mt");
        addOutputVerificationTest("MYT-656 Generic Supertype Kinds", passPath + "myt656GenericSupertypeKinds.mt");

        // === MYT-656: MYT-558's views of an open generic receiver follow the same rule ===
        addOutputVerificationTest("MYT-656 Open Receiver Concrete Super", passPath + "myt656OpenReceiverConcreteSuper.mt");
        addMtcRoundTripTest("MYT-656 Open Receiver Concrete Super (.mtc)",
                            passPath + "myt656OpenReceiverConcreteSuper.mt");
        addTestFromFile("MYT-656 Generic Superclass Is Nullable", errorPath + "myt656GenericSuperclassNullable.mt",
                        TestType::ERROR_EXPECTED, "Cannot assign nullable value to non-nullable type 'Class'");
    }
}
