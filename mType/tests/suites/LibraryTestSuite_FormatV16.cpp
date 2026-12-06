#include "LibraryTestSuite.hpp"
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <memory>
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
#include "../../services/ImportManager.hpp"
#include "../../services/OptimizationService.hpp"
#include "../../lexer/Lexer.hpp"
#include "../../parser/Parser.hpp"
#include "../../types/RecordedType.hpp"
#include "../../vm/compiler/BytecodeCompiler.hpp"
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

        void requireEq(const std::string& expected, const std::string& actual, const std::string& what)
        {
            require(expected == actual, what + ": expected '" + expected + "', got '" + actual + "'");
        }

        void requireInt(int64_t expected, const value::Value& actual, const std::string& what)
        {
            require(value::isInt(actual), what + ": expected an int");
            require(value::asInt(actual) == expected,
                    what + ": expected " + std::to_string(expected) + ", got " + std::to_string(value::asInt(actual)));
        }

        // A fixture compiled to a temporary .mtc, removed with the object.
        struct CompiledFixture
        {
            fs::path dir;
            std::string mtcPath;

            explicit CompiledFixture(const char* source = kSource)
                : dir(fs::temp_directory_path() / ("format_v16_" + fs::path(source).stem().string()))
            {
                require(fs::exists(source), std::string("fixture not found at: ") + source);
                fs::create_directories(dir);
                mtcPath = (dir / (fs::path(source).stem().string() + ".mtc")).string();
                ScriptInterpreter compiler;
                compiler.compileToFile(source, mtcPath);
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
            // MYT-596 (format v17): the declared `?` of each parameter.
            require(node->findInstanceMethod("link", 2)->isParameterNullable(0),
                    loader + ": Node.link's first parameter should be nullable");
            require(!node->findInstanceMethod("link", 2)->isParameterNullable(1),
                    loader + ": Node.link's second parameter should not be nullable");

            auto finder = env->findInterface("Finder");
            require(finder != nullptr, loader + ": Finder not registered");
            require(finder->findMethod("find", 1)->returnNullable, loader + ": Finder.find should return a nullable");
            require(!finder->findMethod("count", 0)->returnNullable,
                    loader + ": Finder.count should not return a nullable");
            // MYT-615 (format v17): the declared `?` of each parameter.
            require(finder->findMethod("accept", 2)->isParameterNullable(0),
                    loader + ": Finder.accept's first parameter should be nullable");
            require(!finder->findMethod("accept", 2)->isParameterNullable(1),
                    loader + ": Finder.accept's second parameter should not be nullable");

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

        // === MYT-612: declared member types in class metadata ===
        const char* const kMemberTypesSource = "mType/tests/testFiles/library/pass/myt612LibraryMemberTypes.mt";
        const std::string kConsumers = "mType/tests/testFiles/library/consumers/myt612/";

        std::string typeText(const ::types::UnifiedTypePtr& type)
        {
            return type ? type->toString() : "<none>";
        }

        void requireSameMethod(const runtimeTypes::klass::MethodDefinition& expected,
                               const runtimeTypes::klass::MethodDefinition& actual, const std::string& what)
        {
            require(expected.getReturnType() == actual.getReturnType(), what + ": return value type");
            require(typeText(expected.getUnifiedReturnType()) == typeText(actual.getUnifiedReturnType()),
                    what + ": return type " + typeText(actual.getUnifiedReturnType()) + ", source has " +
                        typeText(expected.getUnifiedReturnType()));
            require(expected.getTypeSignature() == actual.getTypeSignature(),
                    what + ": parameters (" + actual.getTypeSignature() + "), source has (" +
                        expected.getTypeSignature() + ")");
            const auto& expectedParams = expected.getUnifiedParameters();
            const auto& actualParams = actual.getUnifiedParameters();
            require(expectedParams.size() == actualParams.size(), what + ": parameter count");
            for (size_t i = 0; i < expectedParams.size(); ++i)
            {
                require(typeText(expectedParams[i].second) == typeText(actualParams[i].second),
                        what + ": parameter " + std::to_string(i + 1) + " type " + typeText(actualParams[i].second));
            }
            // MYT-631 (format v18): whether the method changes `this`.
            require(expected.mutatesThis() == actual.mutatesThis(), what + ": changes-this flag");
        }

        // A loaded class's members have the types registering it from source
        // gives (the declared class, not "object").
        void requireSourceMemberTypes(const environment::Environment& source,
                                      const environment::Environment& loaded, const std::string& loader)
        {
            // MYT-631: the comparison below is of two flags; these say which.
            require(source.findClass("Tally")->findInstanceMethod("bump", 0)->mutatesThis(),
                    "source: Tally.bump changes this");
            require(!source.findClass("Tally")->findInstanceMethod("peek", 0)->mutatesThis(),
                    "source: Tally.peek does not change this");
            for (const char* className : {"Holder", "Cell", "Tally"})
            {
                auto expected = source.findClass(className);
                auto actual = loaded.findClass(className);
                require(expected && actual, loader + ": " + className + " not registered");
                for (const auto& [name, field] : expected->getInstanceFields())
                {
                    auto loadedField = actual->getField(name);
                    const std::string what = loader + ": " + className + "." + name;
                    require(loadedField != nullptr, what + " missing");
                    require(field->getType() == loadedField->getType(), what + ": value type");
                    require(typeText(field->getUnifiedType()) == typeText(loadedField->getUnifiedType()),
                            what + ": type " + typeText(loadedField->getUnifiedType()) + ", source has " +
                                typeText(field->getUnifiedType()));
                }
                for (const auto& [name, overloads] : expected->getInstanceMethods())
                {
                    const size_t arity = overloads.front()->getParameters().size() - 1;
                    requireSameMethod(*overloads.front(), *actual->findInstanceMethod(name, arity),
                                      loader + ": " + className + "." + name);
                }
            }
            requireSameMethod(*source.findClass("Holder")->findStaticMethod("make", 0),
                              *loaded.findClass("Holder")->findStaticMethod("make", 0), loader + ": Holder::make");
            auto expectedSource = source.findInterface("Source");
            auto actualSource = loaded.findInterface("Source");
            for (const auto& signature : expectedSource->getMethodSignatures())
            {
                const auto* loadedSignature = actualSource->findMethod(signature.name, signature.parameters.size());
                require(loadedSignature != nullptr, loader + ": Source." + signature.name + " missing");
                require(typeText(signature.returnType) == typeText(loadedSignature->returnType),
                        loader + ": Source." + signature.name + " return type " + typeText(loadedSignature->returnType));
                for (size_t i = 0; i < signature.parameters.size(); ++i)
                {
                    require(typeText(signature.parameters[i].second) == typeText(loadedSignature->parameters[i].second),
                            loader + ": Source." + signature.name + " parameter type");
                }
            }
        }

        // Consumer source compiled against a library's stubs, as ProjectBuilder
        // compiles a project that depends on a .mtcLib. The error text, or ""
        // when it compiles.
        std::string compileAgainstStubs(const BytecodeProgram& libraryProgram, const std::string& consumerPath)
        {
            require(fs::exists(consumerPath), "consumer not found at: " + consumerPath);
            project::mtclib::MtcLibProgram library;
            library.bytecodeProgram = libraryProgram;
            environment::EnvironmentBuilder envBuilder;
            auto env = envBuilder.build();
            project::mtclib::LibrarySymbolProvider::registerLibrarySymbols(library, env);

            auto importManager = std::make_unique<services::ImportManager>();
            importManager->setCurrentFilePath(consumerPath);
            services::ImportManager* imports = importManager.get();
            lexer::Lexer lex(consumerPath);
            parser::Parser parser(lex, std::move(importManager));
            try
            {
                auto ast = parser.parseProgram();
                env->setImportManager(imports);
                imports->resolveAllImports(ast.get());
                services::OptimizationService optimizer;
                ast = optimizer.applyOptimizations(std::move(ast), env);
                vm::compiler::BytecodeCompiler compiler(env, true);
                compiler.compile(ast.get());
            }
            catch (const std::exception& e)
            {
                return e.what();
            }
            return "";
        }
    }

    void LibraryTestSuite::setupFormatV16Tests()
    {
        // MYT-596 / MYT-615: also the v17 additions (parameter nullability).
        // MYT-631: and v18 (whether a method changes `this`).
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
                method.parameterTypes = {"Holder", "int"};
                method.parameterNames = {"other", "weight"};
                method.parameterNullable = {true, false};  // v17
                method.mutatesThis = true;  // v18 (MYT-631)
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
                sig.parameterTypes = {"int", "Holder"};
                sig.parameterNames = {"limit", "candidate"};
                sig.parameterNullable = {false, true};  // v17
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
                require(loaded.instanceMethods.at(0).parameterNullable == method.parameterNullable,
                        "method parameter nullability");
                require(loaded.instanceMethods.at(0).mutatesThis, "method changes-this flag");
                const auto& loadedCtor = loaded.constructors.at(0);
                require(loadedCtor.access == static_cast<uint8_t>(ast::AccessModifier::PROTECTED), "constructor access");
                require(loadedCtor.trivial, "constructor trivial flag");
                require(loadedCtor.trivialAssignments.size() == 1 && loadedCtor.trivialAssignments[0].first == "value" &&
                            loadedCtor.trivialAssignments[0].second == 0,
                        "constructor field copies");
                require(back.getInterfaces().at(0).methods.at(0).returnNullable, "interface return nullability");
                require(back.getInterfaces().at(0).methods.at(0).parameterNullable == sig.parameterNullable,
                        "interface parameter nullability");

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

        // MYT-612: a lambda in a frame with 32 locals captures 36 variables,
        // more operands than the .mtc reader allowed (64), and keeps its
        // per-iteration capture when loaded (313233, not 333333).
        addCallbackTest("MYT-612 a lambda with many captures runs from .mtc",
            "",
            [](ScriptAPI&) {
                const char* const source = "mType/tests/testFiles/library/pass/myt612LambdaManyLocals.mt";
                require(fs::exists(source), std::string("fixture not found at: ") + source);
                const fs::path dir = fs::temp_directory_path() / "myt612_lambda_mtc";
                fs::create_directories(dir);
                const std::string mtcPath = (dir / "myt612LambdaManyLocals.mtc").string();
                {
                    ScriptInterpreter compiler;
                    compiler.compileToFile(source, mtcPath);
                }
                ScriptInterpreter fromBytecode;
                fromBytecode.loadCompiledBytecode(mtcPath);
                requireInt(313233, fromBytecode.callFunction("manyLocals"), "manyLocals() from .mtc");
                std::error_code ignored;
                fs::remove_all(dir, ignored);
            });

        // === MYT-612: class metadata records declared member types ===
        addCallbackTest("MYT-612 class metadata records declared member types",
            "",
            [](ScriptAPI&) {
                CompiledFixture fixture(kMemberTypesSource);
                const auto program = fixture.program();
                const BytecodeProgram::ClassMetadata* holder = nullptr;
                for (const auto& classMeta : program.getClasses())
                {
                    if (classMeta.name == "Holder") holder = &classMeta;
                }
                require(holder != nullptr, "Holder metadata");
                auto fieldType = [&](const std::string& name) {
                    for (const auto& field : holder->instanceFields)
                    {
                        if (field.name == name) return field.type;
                    }
                    return std::string("<missing>");
                };
                requireEq(std::string("int"), fieldType("count"), "Holder.count");
                requireEq(std::string("Box"), fieldType("sure"), "Holder.sure");
                requireEq(std::string("Box"), fieldType("maybe"), "Holder.maybe (nullability is recorded apart)");
                requireEq(std::string("Box[]"), fieldType("many"), "Holder.many");
                for (const auto& method : holder->instanceMethods)
                {
                    if (method.name == "get" || method.name == "find")
                        requireEq(std::string("Box"), method.returnType, "Holder." + method.name + " return");
                    if (method.name == "put")
                        requireEq(std::string("Box"), method.parameterTypes.at(0), "Holder.put parameter");
                }
                requireEq(std::string("Box"), holder->staticMethods.at(0).returnType, "Holder::make return");
                for (const auto& iface : program.getInterfaces())
                {
                    if (iface.name != "Source") continue;
                    for (const auto& sig : iface.methods)
                    {
                        if (sig.name == "next") requireEq(std::string("Box"), sig.returnType, "Source.next return");
                        if (sig.name == "take") requireEq(std::string("Box"), sig.parameterTypes.at(0), "Source.take parameter");
                    }
                }
            });

        addCallbackTest("MYT-612 loaded classes have the member types of source",
            kMemberTypesSource,
            [](ScriptAPI& api) {
                CompiledFixture fixture(kMemberTypesSource);
                ScriptInterpreter fromBytecode;
                fromBytecode.loadCompiledBytecode(fixture.mtcPath);
                requireSourceMemberTypes(*api.getEnvironment(), *fromBytecode.getEnvironment(), ".mtc");

                project::mtclib::MtcLibProgram library;
                library.bytecodeProgram = fixture.program();
                environment::EnvironmentBuilder envBuilder;
                auto stubs = envBuilder.build();
                project::mtclib::LibrarySymbolProvider::registerLibrarySymbols(library, stubs);
                requireSourceMemberTypes(*api.getEnvironment(), *stubs, ".mtcLib stubs");
            });

        addCallbackTest("MYT-612 a consumer compiles against a library's member types",
            "",
            [](ScriptAPI&) {
                CompiledFixture fixture(kMemberTypesSource);
                const auto program = fixture.program();
                const std::string valid = compileAgainstStubs(program, kConsumers + "validUse.mt");
                require(valid.empty(), "validUse.mt should compile, got: " + valid);

                const std::pair<const char*, const char*> errors[] = {
                    {"returnWrongClass.mt", "cannot assign Box to Tag"},
                    {"fieldWrongClass.mt", "cannot assign Box to Tag"},
                    {"arrayFieldWrongClass.mt", "cannot assign Box[] to Tag[]"},
                    {"interfaceReturnWrongClass.mt", "cannot assign Box to Tag"},
                    {"interfaceParamWrongClass.mt", "parameter 1 expects Box but got Tag"},
                    {"nullableReturnReceiver.mt", "nullable receiver"},
                    {"nullableFieldReceiver.mt", "nullable receiver"},
                    {"genericReturnWrongClass.mt", "cannot assign Box to Tag"},
                    // MYT-613: calls to a library class's methods are checked
                    // against the class definition's declared signature. They
                    // were checked against the function metadata of the
                    // consumer's own program, which has none for a library's
                    // methods, so any argument compiled and a static call's
                    // result had no type.
                    {"paramWrongClass.mt", "parameter 1 expects Box but got Tag"},
                    {"staticReturnWrongClass.mt", "cannot assign Box to Tag"},
                    {"staticParamWrongClass.mt", "parameter 1 expects Box but got Tag"},
                    {"paramNullable.mt", "Cannot pass nullable value to non-nullable parameter 1 of 'put'"},
                    // MYT-631: the stubs say which value-class methods change `this`.
                    {"valueMethodOnFinal.mt", "Cannot call 'bump' on final variable 't'"},
                    {"paramCount.mt", "expects 1 parameter(s) but got 2"},
                };
                std::string failures;
                for (const auto& [file, expected] : errors)
                {
                    const std::string error = compileAgainstStubs(program, kConsumers + file);
                    if (error.find(expected) == std::string::npos)
                    {
                        failures += std::string("\n  ") + file + ": expected '" + expected + "', got '" +
                                    (error.empty() ? "no error" : error.substr(0, 160)) + "'";
                    }
                }
                require(failures.empty(), "consumers compiled against the stubs:" + failures);
            });

        // MYT-612 (hot reload, P12): code warmed on a class (field inline
        // caches, JIT, the constructor fast path) and then a reloaded program
        // whose class of the same name has another field layout. Each version
        // must read its own layout, in both orders.
        addCallbackTest("MYT-612 a reloaded class with a new field layout",
            "",
            [](ScriptAPI&) {
                CompiledFixture v1("mType/tests/testFiles/library/pass/myt612ReloadV1.mt");
                CompiledFixture v2("mType/tests/testFiles/library/pass/myt612ReloadV2.mt");
                ScriptInterpreter host;
                host.loadCompiledBytecode(v1.mtcPath);
                requireInt(45000, host.callFunction("run"), "version 1");
                requireInt(45000, host.callFunction("run"), "version 1, warm");
                host.loadCompiledBytecode(v2.mtcPath);
                requireInt(345000, host.callFunction("run"), "version 2 after version 1");
                requireInt(345000, host.callFunction("run"), "version 2, warm");
                host.loadCompiledBytecode(v1.mtcPath);
                requireInt(45000, host.callFunction("run"), "version 1 again");
            });

        addCallbackTest("MYT-612 recorded member types read as declared",
            "",
            [](ScriptAPI&) {
                using ::types::RecordedType;
                requireEq(std::string("int"), typeText(RecordedType::unifiedType("int")), "int");
                requireEq(std::string("<none>"), typeText(RecordedType::unifiedType("object")),
                          "a record written before MYT-612 is untyped");
                require(RecordedType::valueType("object") == value::ValueType::OBJECT, "object value type");
                require(RecordedType::valueType("Box[]") == value::ValueType::OBJECT, "an array member is an OBJECT");
                require(RecordedType::valueType("float") == value::ValueType::FLOAT, "float value type");
                auto nested = RecordedType::unifiedType("Map<String, List<Box?>>[]");
                require(nested != nullptr, "a nested parameterized array reads");
                require(nested->isArray(), "Map<...>[] is an array");
                require(RecordedType::unifiedType("Box<Int") == nullptr, "an unbalanced record is untyped");
                require(RecordedType::parameterType("Box[]").basicType == value::ValueType::ARRAY,
                        "an array parameter keeps its precise form");
                require(RecordedType::parameterType("Box").isClass(), "a class parameter keeps its class");
            });
    }
}
