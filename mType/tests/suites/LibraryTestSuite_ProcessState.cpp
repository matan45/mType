#include "LibraryTestSuite.hpp"
#include <stdexcept>
#include <string>
#include <vector>
#include "../../environment/Environment.hpp"
#include "../../environment/registry/ClassDefinition.hpp"
#include "../../environment/registry/ClassRegistry.hpp"
#include "../../gc/GC.hpp"
#include "../../gc/GCCoordinator.hpp"
#include "../../net/SocketRegistry.hpp"
#include "../../services/ScriptAPI.hpp"
#include "../../services/ScriptInterpreter.hpp"
#include "../../value/ObjectInstance.hpp"
#include "../../value/ObjectInstancePool.hpp"
#include "../../value/StringCache.hpp"
#include "../../vm/bytecode/BytecodeProgram.hpp"
#include "../../vm/runtime/VirtualMachine.hpp"
#include <set>
#include "../../value/ValueObject.hpp"
#include "../../value/ValueShim.hpp"

// MYT-613 (item 5): state that every ScriptInterpreter of a process shares.
// A host may run several interpreters, one after another or at once; what one
// leaves in a process-wide cache must not reach the next.
namespace tests::testSuite
{
    using namespace testFramework;
    using namespace services;

    namespace
    {
        const char* const kBoxes = "mType/tests/testFiles/library/pass/myt613BoxesOfStoreBackedSets.mt";

        // The class definition of a box, in either form a box takes.
        const runtimeTypes::klass::ClassDefinition* classOf(const value::Value& box)
        {
            if (value::isValueObject(box))
            {
                const auto object = value::asValueObject(box);
                return object ? object->getClassDefinition().get() : nullptr;
            }
            if (value::isAnyObject(box))
            {
                const auto* object = value::asObjectInstanceRaw(box);
                return object ? object->getClassDefinitionRaw() : nullptr;
            }
            return nullptr;
        }

        // `function` returns a key read back from a store-backed set: a box
        // from the process-wide box caches. It must be of `className` as this
        // interpreter registered it.
        void requireOwnClass(ScriptInterpreter& interpreter, const std::string& function,
                             const std::string& className, const std::string& which,
                             std::vector<std::string>& failures)
        {
            const value::Value box = interpreter.callFunction(function);
            const auto registered = interpreter.getEnvironment()->getClassRegistry()->findClass(className);
            if (!registered)
            {
                failures.push_back(which + ": class " + className + " is not registered");
            }
            else if (classOf(box) != registered.get())
            {
                failures.push_back(which + ": " + function + "() returned a " + className +
                                   " of another interpreter's class definition");
            }
        }

        void checkBoxesBelongToTheirInterpreter()
        {
            std::vector<std::string> failures;
            for (const char* which : {"first interpreter", "second interpreter"})
            {
                ScriptInterpreter interpreter;
                interpreter.parseAndRegisterClasses(kBoxes);
                requireOwnClass(interpreter, "intKey", "Int", which, failures);
                requireOwnClass(interpreter, "boolKey", "Bool", which, failures);
                requireOwnClass(interpreter, "floatKey", "Float", which, failures);
                requireOwnClass(interpreter, "stringKey", "String", which, failures);
                requireOwnClass(interpreter, "emptyStringKey", "String", which, failures);
            }
            if (failures.empty())
            {
                return;
            }
            std::string message = "MYT-613: a cached box must have the class of the interpreter that asked for it:";
            for (const auto& failure : failures)
            {
                message += "\n  - " + failure;
            }
            throw std::runtime_error(message);
        }

        void require(bool condition, const std::string& message)
        {
            if (!condition) throw std::runtime_error(message);
        }

        // Every live interpreter's VM is a GC root owner, and only while it
        // lives.
        void checkGcRootOwnersFollowInterpreters()
        {
            auto* coordinator = gc::GC::get();
            require(coordinator != nullptr, "the GC is not initialized");
            const size_t before = coordinator->rootCollectorCount();
            {
                ScriptInterpreter first;
                require(coordinator->rootCollectorCount() == before + 1,
                        "MYT-613: a new interpreter must register its own GC root collector");
                {
                    ScriptInterpreter second;
                    require(coordinator->rootCollectorCount() == before + 2,
                            "MYT-613: a second interpreter must not take over the first one's GC root collector");
                }
                require(coordinator->rootCollectorCount() == before + 1,
                        "MYT-613: a destroyed interpreter must remove its GC root collector");
                // Used to call the destroyed interpreter's collector.
                coordinator->collectRoots();
            }
            require(coordinator->rootCollectorCount() == before,
                    "MYT-613: destroyed interpreters must leave no GC root collector behind");
        }

        bool socketIsOpen(int handle)
        {
            try
            {
                net::SocketRegistry::instance().getSocket(handle);
                return true;
            }
            catch (const std::exception&)
            {
                return false;
            }
        }

        void checkTeardownClosesOwnSocketsOnly()
        {
            const char* const bootstrap = "mType/tests/testFiles/library/pass/myt613SocketOwner.mt";
            ScriptInterpreter keeper;
            keeper.parseAndRegisterClasses(bootstrap);
            const int kept = static_cast<int>(value::asInt(keeper.callFunction("openSocket")));
            int closed = 0;
            {
                ScriptInterpreter other;
                other.parseAndRegisterClasses(bootstrap);
                closed = static_cast<int>(value::asInt(other.callFunction("openSocket")));
                require(socketIsOpen(closed), "the second interpreter's socket was not registered");
            }
            require(!socketIsOpen(closed),
                    "MYT-613: an interpreter's teardown must close the sockets it opened");
            require(socketIsOpen(kept),
                    "MYT-613: an interpreter's teardown must not close another interpreter's sockets");
        }

        // MYT-629: an interpreter's class definitions die with it, and the
        // instance pool's buckets keyed by them go too. It kept one bucket
        // (up to 32 pooled instances) per class per interpreter.
        void checkPoolBucketsDieWithTheirClasses()
        {
            const char* const bootstrap = "mType/tests/testFiles/library/pass/myt629PoolBootstrap.mt";
            auto runOne = [bootstrap]() {
                ScriptInterpreter interpreter;
                interpreter.parseAndRegisterClasses(bootstrap);
                require(value::asInt(interpreter.callFunction("makeSome")) == 1225,
                        "makeSome() should return 0 + 1 + ... + 49");
            };
            auto& pool = value::ObjectInstancePool::getInstance();
            runOne();  // process-wide caches settle on one interpreter's classes
            const size_t before = pool.bucketCount();
            for (int i = 0; i < 5; ++i)
            {
                runOne();
            }
            require(pool.bucketCount() <= before,
                    "MYT-629: the instance pool kept buckets of dead interpreters' classes (" +
                    std::to_string(before) + " buckets before five more interpreters, " +
                    std::to_string(pool.bucketCount()) + " after)");
        }

        std::set<std::string> lambdaNamesOf(const char* bootstrap)
        {
            ScriptInterpreter interpreter;
            interpreter.parseAndRegisterClasses(bootstrap);
            std::set<std::string> names;
            const auto* program = interpreter.getVM()->getProgram();
            require(program != nullptr, "the bootstrap left no program");
            for (const auto& [name, metadata] : program->getFunctions())
            {
                if (name.rfind("__lambda_", 0) == 0)
                {
                    names.insert(name);
                }
            }
            return names;
        }

        // MYT-629: lambda names were `__lambda_<N>` with a process-wide N, so
        // the same source compiled to other names (and another .mtc) after
        // other compiles.
        void checkLambdaNamesDoNotDependOnEarlierCompiles()
        {
            const char* const bootstrap = "mType/tests/testFiles/library/pass/myt629LambdaNames.mt";
            const auto first = lambdaNamesOf(bootstrap);
            const auto second = lambdaNamesOf(bootstrap);
            require(first.size() == 2, "the bootstrap's two lambdas should be compiled as functions, got " +
                                           std::to_string(first.size()));
            require(first == second, "MYT-629: the same source compiled twice must give its lambdas the same names");
            require(first.count("__lambda_0") == 1 && first.count("__lambda_1") == 1,
                    "MYT-629: a program's lambdas are numbered from 0");
        }

        // MYT-629: reflection matched classes by name across the process:
        // forName("Foo") in the second interpreter returned the first one's Foo.
        void checkReflectionSeesItsOwnInterpretersClass()
        {
            ScriptInterpreter alpha;
            alpha.parseAndRegisterClasses("mType/tests/testFiles/library/pass/myt629ReflectFooAlpha.mt");
            ScriptInterpreter beta;
            beta.parseAndRegisterClasses("mType/tests/testFiles/library/pass/myt629ReflectFooBeta.mt");
            const value::Value alphaField = alpha.callFunction("fooFieldName");
            const value::Value betaField = beta.callFunction("fooFieldName");
            require(value::isAnyString(alphaField) && std::string(value::asStringView(alphaField)) == "alpha",
                    "MYT-629: the first interpreter's Foo has the field alpha");
            require(value::isAnyString(betaField) && std::string(value::asStringView(betaField)) == "beta",
                    "MYT-629: the second interpreter's forName(\"Foo\") must reflect on its own Foo (field beta)");
        }

        // MYT-629: the String box cache is keyed by StringPool id; it now
        // holds the interned string, so the id stays valid and the same text
        // gets the same box. A string nobody else held left the pool between
        // calls and came back under a new id: every call missed.
        void checkStringCacheHitsForUnheldText()
        {
            ScriptInterpreter interpreter;
            interpreter.parseAndRegisterClasses(kBoxes);
            auto stringClass = interpreter.getEnvironment()->getClassRegistry()->findClass("String");
            require(stringClass != nullptr, "the bootstrap should register String");
            const std::string text = "myt629 text that nothing else interns";
            auto first = value::StringCache::getString(text, stringClass);
            auto second = value::StringCache::getString(text, stringClass);
            require(first != nullptr, "the cache should give a box for an internable string");
            require(first == second, "MYT-629: the same text must get the cached box the second time");
        }

        // MYT-641: the harness resets the GC before every test, and the GC's
        // tracker is shared by every interpreter of the process. The reset
        // forgot the tracked objects of an interpreter that was still alive
        // (the cycle collector could never free its cycles afterwards), and
        // the harness itself kept one alive across the reset.
        void checkGcResetKeepsALiveInterpretersObjects()
        {
            auto& tracker = gc::GCTracker::getInstance();
            void* tracked = nullptr;
            {
                ScriptInterpreter keeper;
                keeper.parseAndRegisterClasses("mType/tests/testFiles/library/pass/myt641GcTracked.mt");
                const value::Value held = keeper.callFunction("makeLink");
                tracked = value::isAnyObject(held) ? value::asObjectInstanceRaw(held) : nullptr;
                require(tracked != nullptr && tracker.getHeader(tracked) != nullptr,
                        "makeLink() should return an object the GC tracks");

                gc::GC::reset();
                require(tracker.getHeader(tracked) != nullptr,
                        "MYT-641: a GC reset must keep the tracked objects of an interpreter that is alive");
                require(tracker.isObjectAlive(tracked), "the kept entry should still refer to the live object");
            }
            // The object died with its interpreter: now the reset drops its entry.
            gc::GC::reset();
            require(tracker.getHeader(tracked) == nullptr,
                    "a GC reset should drop the entries of objects that are dead");
        }

        // The harness used to build a second interpreter in TestCase::execute
        // and keep it for the whole test, so no test ever ran with the one
        // live interpreter the process-wide resets assume.
        void checkHarnessKeepsNoSecondInterpreter()
        {
            auto* coordinator = gc::GC::get();
            require(coordinator != nullptr, "the GC is not initialized");
            require(coordinator->rootCollectorCount() == 1,
                    "MYT-641: a test should run with one live interpreter (its own), found " +
                    std::to_string(coordinator->rootCollectorCount()) +
                    " (the harness built another, or an earlier test left one alive)");
        }
    }

    void LibraryTestSuite::setupProcessStateTests()
    {
        // The Int / Bool / Float / String box caches are process-wide and
        // were filled by whichever interpreter asked first: every later
        // interpreter (and a host's program after a reload) got boxes of the
        // first one's class definitions.
        addCallbackTest("MYT-613 a cached box has the class of its own interpreter",
            "",
            [](ScriptAPI&) { checkBoxesBelongToTheirInterpreter(); });

        // The GC had one root-collector slot: the newest VirtualMachine took
        // it and kept it after its own destruction.
        addCallbackTest("MYT-613 each live interpreter is a GC root owner",
            "",
            [](ScriptAPI&) { checkGcRootOwnersFollowInterpreters(); });

        // ~ScriptInterpreter closed every socket and server of the process.
        addCallbackTest("MYT-613 an interpreter's teardown closes its own sockets only",
            "",
            [](ScriptAPI&) { checkTeardownClosesOwnSocketsOnly(); });

        // === MYT-629: what the MYT-613 audit left ===
        addCallbackTest("MYT-629 an instance-pool bucket dies with its class",
            "",
            [](ScriptAPI&) { checkPoolBucketsDieWithTheirClasses(); });
        addCallbackTest("MYT-629 lambda names do not depend on earlier compiles",
            "",
            [](ScriptAPI&) { checkLambdaNamesDoNotDependOnEarlierCompiles(); });
        addCallbackTest("MYT-629 reflection sees each interpreter's own class",
            "",
            [](ScriptAPI&) { checkReflectionSeesItsOwnInterpretersClass(); });
        addCallbackTest("MYT-629 the String box cache hits for text nobody else holds",
            "",
            [](ScriptAPI&) { checkStringCacheHitsForUnheldText(); });

        // === MYT-641: the harness's GC reset and live interpreters ===
        addCallbackTest("MYT-641 a GC reset keeps a live interpreter's tracked objects",
            "",
            [](ScriptAPI&) { checkGcResetKeepsALiveInterpretersObjects(); });
        addCallbackTest("MYT-641 a test runs with one live interpreter",
            "",
            [](ScriptAPI&) { checkHarnessKeepsNoSecondInterpreter(); });
    }
}
