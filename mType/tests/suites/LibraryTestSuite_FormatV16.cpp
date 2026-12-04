#include "LibraryTestSuite.hpp"
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <string>
#include "../../ast/AccessModifier.hpp"
#include "../../environment/Environment.hpp"
#include "../../environment/EnvironmentBuilder.hpp"
#include "../../environment/registry/ClassDefinition.hpp"
#include "../../environment/registry/ConstructorDefinition.hpp"
#include "../../environment/registry/FieldDefinition.hpp"
#include "../../environment/registry/InterfaceDefinition.hpp"
#include "../../environment/registry/MethodDefinition.hpp"
#include "../../project/mtclib/LibrarySymbolProvider.hpp"
#include "../../project/mtclib/MtcLibFormat.hpp"
#include "../../services/ScriptAPI.hpp"
#include "../../services/ScriptInterpreter.hpp"
#include "../../value/ValueShim.hpp"
#include "../../vm/bytecode/BytecodeProgram.hpp"

// MYT-611: the facts a program loaded from .mtc / .mtcLib used to lose
// (format v16): parameter types, nullability, constructor access, trivial
// constructors and the implicit constructor of a class that declares none.
namespace tests::testSuite
{
    using namespace testFramework;
    using namespace services;

    namespace
    {
        namespace fs = std::filesystem;
        using vm::bytecode::BytecodeProgram;
        using runtimeTypes::klass::FieldNullability;

        const char* const kSource = "mType/tests/testFiles/library/pass/myt611MtcFacts.mt";

        void require(bool cond, const std::string& msg)
        {
            if (!cond) throw std::runtime_error(msg);
        }

        void requireInt(int64_t expected, const value::Value& actual, const std::string& what)
        {
            require(value::isInt(actual), what + ": expected an int");
            require(value::asInt(actual) == expected,
                    what + ": expected " + std::to_string(expected) + ", got " + std::to_string(value::asInt(actual)));
        }

        // The fixture compiled to a temporary .mtc, removed with the object.
        struct CompiledFixture
        {
            fs::path dir = fs::temp_directory_path() / "myt611_format_v16";
            std::string mtcPath;

            CompiledFixture()
            {
                require(fs::exists(kSource), std::string("fixture not found at: ") + kSource);
                fs::create_directories(dir);
                mtcPath = (dir / "myt611MtcFacts.mtc").string();
                ScriptInterpreter compiler;
                compiler.compileToFile(kSource, mtcPath);
                require(fs::exists(mtcPath), ".mtc not produced at: " + mtcPath);
            }

            ~CompiledFixture()
            {
                std::error_code ignored;
                fs::remove_all(dir, ignored);
            }

            BytecodeProgram program() const
            {
                std::ifstream in(mtcPath, std::ios::binary);
                require(in.good(), "cannot open compiled .mtc");
                return BytecodeProgram::deserialize(in);
            }
        };

        // The probe functions return the same values from source and from
        // bytecode.
        template <typename Host>
        void requireProbes(Host& interpreter, const std::string& origin)
        {
            // The implicit constructor of P and Q runs the field initializers
            // (a loaded class had no constructor: 0, "", 0).
            requireInt(1512, interpreter.callFunction("initializers"), "initializers " + origin);
            // A float and a string parameter in a function compiled by the
            // JIT (a loaded function had no parameter types: 300, "299").
            requireInt(1900, interpreter.callFunction("typedParams"), "typedParams " + origin);
            requireInt(45450, interpreter.callFunction("points"), "points " + origin);
            requireInt(4, interpreter.callFunction("hidden"), "hidden " + origin);
        }

        // What both loaders must restore on the definitions they build.
        void requireLoadedFacts(const std::shared_ptr<environment::Environment>& env, const std::string& loader)
        {
            auto node = env->findClass("Node");
            require(node != nullptr, loader + ": Node not registered");
            require(node->getField("next")->getDeclaredNullability() == FieldNullability::Nullable,
                    loader + ": Node.next should be nullable");
            require(node->getField("id")->getDeclaredNullability() == FieldNullability::NonNull,
                    loader + ": Node.id should be non-null");
            require(node->findInstanceMethod("find", 1)->isReturnNullable(),
                    loader + ": Node.find should return a nullable");
            require(!node->findInstanceMethod("self", 0)->isReturnNullable(),
                    loader + ": Node.self should not return a nullable");

            auto finder = env->findInterface("Finder");
            require(finder != nullptr, loader + ": Finder not registered");
            require(finder->findMethod("find", 1)->returnNullable, loader + ": Finder.find should return a nullable");
            require(!finder->findMethod("count", 0)->returnNullable,
                    loader + ": Finder.count should not return a nullable");

            auto hidden = env->findClass("Hidden");
            require(hidden->findConstructor(1)->getAccessModifier() == ast::AccessModifier::PRIVATE,
                    loader + ": Hidden's constructor should be private");

            auto point = env->findClass("Point");
            const auto* pointCtor = point->findConstructor(2);
            require(pointCtor->isTrivialConstructor(), loader + ": Point's constructor should be trivial");
            const auto& copies = pointCtor->getTrivialFieldIndexAssignments();
            require(copies.size() == 2, loader + ": Point's constructor should copy two fields, has " +
                                            std::to_string(copies.size()));
            for (const auto& [fieldIndex, parameterIndex] : copies)
            {
                const std::string expectedField = parameterIndex == 0 ? "x" : "y";
                require(fieldIndex == point->getFieldIndex(expectedField),
                        loader + ": Point." + expectedField + " has a stale field index");
            }

            // A class with field initializers: its implicit constructor
            // exists and must run its bytecode (never the fast path).
            const auto* implicitCtor = env->findClass("P")->findConstructor(0);
            require(implicitCtor != nullptr, loader + ": P should have its implicit constructor");
            require(!implicitCtor->isTrivialConstructor(), loader + ": P's constructor runs initializers");
        }
    }

    void LibraryTestSuite::setupFormatV16Tests()
    {
        addCallbackTest("MYT-611 v16 metadata round-trips through serialization",
            "",
            [](ScriptAPI&) {
                BytecodeProgram prog;

                BytecodeProgram::ClassMetadata classMeta;
                classMeta.name = "Holder";
                BytecodeProgram::FieldMetadata field;
                field.name = "next";
                field.type = "object";
                field.isStatic = field.isFinal = field.isPrivate = field.isProtected = false;
                field.nullability = static_cast<uint8_t>(FieldNullability::Nullable);
                classMeta.instanceFields.push_back(field);
                BytecodeProgram::MethodMetadata method;
                method.name = "find";
                method.returnType = "object";
                method.isStatic = method.isFinal = method.isPrivate = method.isProtected = method.isAbstract = false;
                method.startOffset = 0;
                method.returnNullable = true;
                classMeta.instanceMethods.push_back(method);
                BytecodeProgram::ConstructorMetadata ctor;
                ctor.parameterTypes = {"int"};
                ctor.parameterNames = {"v"};
                ctor.startOffset = 0;
                ctor.access = static_cast<uint8_t>(ast::AccessModifier::PROTECTED);
                ctor.trivial = true;
                ctor.trivialAssignments = {{"value", 0}};
                classMeta.constructors.push_back(ctor);
                classMeta.isAbstract = classMeta.isFinal = classMeta.isValueClass = false;
                prog.registerClass(classMeta);

                BytecodeProgram::InterfaceMetadata iface;
                iface.name = "Finder";
                BytecodeProgram::InterfaceMethodSignature sig;
                sig.name = "find";
                sig.returnType = "object";
                sig.returnNullable = true;
                iface.methods.push_back(sig);
                prog.addInterface(iface);

                prog.setEntryPoint(0);
                prog.emit(vm::bytecode::OpCode::RETURN);
                BytecodeProgram::FunctionMetadata fn;
                fn.name = "scale";
                fn.startOffset = 0;
                fn.instructionCount = 1;
                fn.localCount = 2;
                fn.parameterCount = 2;
                fn.parameterNames = {"f", "tag"};
                fn.parameterTypes = {"float", "Box<T>"};
                fn.parameterNullable = {false, true};
                fn.returnType = "float";
                fn.isAsync = true;
                fn.genericTypeParameters = {"T"};
                prog.registerFunction("scale", fn);

                std::stringstream ss;
                prog.serialize(ss);
                auto back = BytecodeProgram::deserialize(ss);

                const auto& loaded = back.getClasses().at(0);
                require(loaded.instanceFields.at(0).nullability == static_cast<uint8_t>(FieldNullability::Nullable),
                        "field nullability");
                require(loaded.instanceMethods.at(0).returnNullable, "method return nullability");
                const auto& loadedCtor = loaded.constructors.at(0);
                require(loadedCtor.access == static_cast<uint8_t>(ast::AccessModifier::PROTECTED), "constructor access");
                require(loadedCtor.trivial, "constructor trivial flag");
                require(loadedCtor.trivialAssignments.size() == 1 && loadedCtor.trivialAssignments[0].first == "value" &&
                            loadedCtor.trivialAssignments[0].second == 0,
                        "constructor field copies");
                require(back.getInterfaces().at(0).methods.at(0).returnNullable, "interface return nullability");

                const auto* loadedFn = back.getFunction("scale");
                require(loadedFn != nullptr, "function scale");
                require(loadedFn->parameterTypes == fn.parameterTypes, "function parameter types");
                require(loadedFn->parameterNullable == fn.parameterNullable, "function parameter nullability");
                require(loadedFn->isAsync, "function async flag");
                require(loadedFn->genericTypeParameters == fn.genericTypeParameters, "function type parameters");
                require(!loadedFn->allPrimitiveParams, "a class-typed parameter is not primitive");
            });

        // The probes' values when the fixture runs from source (the framework
        // loads the script before the callback) ...
        addCallbackTest("MYT-611 format fixture probes from source",
            kSource,
            [](ScriptAPI& api) {
                requireProbes(api, "from source");
            });

        // ... and the same values from the compiled bytecode.
        addCallbackTest("MYT-611 a program run from .mtc behaves as from source",
            "",
            [](ScriptAPI&) {
                CompiledFixture fixture;
                ScriptInterpreter fromBytecode;
                fromBytecode.loadCompiledBytecode(fixture.mtcPath);
                requireProbes(fromBytecode, "from .mtc");
            });

        addCallbackTest("MYT-611 classes loaded from .mtc keep nullability, access and trivial constructors",
            "",
            [](ScriptAPI&) {
                CompiledFixture fixture;
                ScriptInterpreter fromBytecode;
                fromBytecode.loadCompiledBytecode(fixture.mtcPath);
                requireLoadedFacts(fromBytecode.getEnvironment(), ".mtc");
            });

        addCallbackTest("MYT-611 library stubs keep nullability, access and trivial constructors",
            "",
            [](ScriptAPI&) {
                CompiledFixture fixture;
                project::mtclib::MtcLibProgram library;
                library.bytecodeProgram = fixture.program();

                environment::EnvironmentBuilder envBuilder;
                auto env = envBuilder.build();
                project::mtclib::LibrarySymbolProvider::registerLibrarySymbols(library, env);
                requireLoadedFacts(env, ".mtcLib stubs");
            });
    }
}
