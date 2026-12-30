#include "LibraryTestSuite.hpp"
#include "../testFramework/TestTempDir.hpp"
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>
#include "../../ast/AccessModifier.hpp"
#include "../../ast/VisibilityModifier.hpp"
#include "../../environment/Environment.hpp"
#include "../../environment/EnvironmentBuilder.hpp"
#include "../../environment/registry/ClassDefinition.hpp"
#include "../../environment/registry/ConstructorDefinition.hpp"
#include "../../environment/registry/FieldDefinition.hpp"
#include "../../environment/registry/FunctionDefinition.hpp"
#include "../../environment/registry/FunctionRegistry.hpp"
#include "../../environment/registry/InterfaceDefinition.hpp"
#include "../../environment/registry/MethodDefinition.hpp"
#include "../../project/mtclib/LibrarySymbolProvider.hpp"
#include "../../project/mtclib/MtcLibFormat.hpp"
#include "../../project/mtclib/MtcLibSerializer.hpp"
#include "../../services/ScriptAPI.hpp"
#include "../../services/ScriptInterpreter.hpp"
#include "../../value/ValueShim.hpp"
#include "../../vm/bytecode/BytecodeFormatVersion.hpp"
#include "../../vm/bytecode/BytecodeProgram.hpp"

// MYT-545: compiled classes carry the reflective facts of source (format v19):
// method async / synthetic / type parameters with bounds / link name,
// constructor link name, class visibility and type-parameter bounds,
// interface annotations and bounds, and the declaring class of every member.
namespace tests::testSuite
{
    using namespace testFramework;
    using namespace services;

    namespace
    {
        namespace fs = std::filesystem;
        using vm::bytecode::BytecodeProgram;
        using runtimeTypes::klass::ClassDefinition;
        using runtimeTypes::klass::MethodDefinition;
        using TypeParameters = std::vector<ast::GenericTypeParameter>;

        const char* const kSource = "mType/tests/testFiles/library/pass/myt545MetadataFacts.mt";
        // probe(): 4*10 + 3, +100 (synthesized equals), +1000 (inherited
        // describe), +10000 (static Ranked::first).
        constexpr int64_t kProbe = 11143;

        void require(bool cond, const std::string& msg)
        {
            if (!cond) throw std::runtime_error(msg);
        }

        void requireEq(const std::string& expected, const std::string& actual, const std::string& what)
        {
            require(expected == actual, what + ": expected '" + expected + "', got '" + actual + "'");
        }

        // "T:Measured;U:" — names with their bounds, in order.
        std::string typeParameterText(const TypeParameters& params)
        {
            std::string text;
            for (const auto& param : params)
            {
                text += param.name + ":";
                for (size_t i = 0; i < param.constraints.size(); ++i)
                {
                    text += (i > 0 ? "&" : "") + param.constraints[i];
                }
                text += ";";
            }
            return text;
        }

        // The fixture compiled to a temporary .mtc, removed with the object.
        struct CompiledFixture
        {
            fs::path dir;
            std::string mtcPath;

            CompiledFixture() : dir(tests::testFramework::TestTempDir::path() / "format_v19_myt545")
            {
                require(fs::exists(kSource), std::string("fixture not found at: ") + kSource);
                fs::create_directories(dir);
                mtcPath = (dir / "myt545MetadataFacts.mtc").string();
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

        void requireSameMethod(const MethodDefinition& expected, const MethodDefinition& actual,
                               const std::string& what)
        {
            require(expected.getIsAsync() == actual.getIsAsync(), what + ": async flag");
            require(expected.isSynthetic() == actual.isSynthetic(), what + ": synthetic flag");
            requireEq(typeParameterText(expected.getGenericTypeParameters()),
                      typeParameterText(actual.getGenericTypeParameters()), what + ": type parameters");
            require(actual.hasKnownTypeParameterNames(), what + ": type parameter names known");
            requireEq(expected.getLinkName(), actual.getLinkName(), what + ": link name");
            requireEq(expected.getDeclaringClassName(), actual.getDeclaringClassName(), what + ": declaring class");
        }

        void requireSameMembers(const ClassDefinition& expected, const ClassDefinition& actual, const std::string& what)
        {
            for (const auto& [name, overloads] : expected.getInstanceMethods())
            {
                for (const auto& method : overloads)
                {
                    const size_t arity = method->getParameters().size() - 1;
                    auto loaded = actual.findInstanceMethod(name, arity);
                    require(loaded != nullptr, what + "." + name + " missing");
                    requireSameMethod(*method, *loaded, what + "." + name);
                }
            }
            for (const auto& [name, overloads] : expected.getStaticMethods())
            {
                for (const auto& method : overloads)
                {
                    auto loaded = actual.findStaticMethod(name, method->getParameters().size());
                    require(loaded != nullptr, what + "::" + name + " missing");
                    requireSameMethod(*method, *loaded, what + "::" + name);
                }
            }
            const auto& ctors = expected.getConstructors();
            const auto& loadedCtors = actual.getConstructors();
            require(ctors.size() == loadedCtors.size(), what + ": constructor count");
            for (size_t i = 0; i < ctors.size(); ++i)
            {
                const std::string ctorWhat = what + " constructor " + std::to_string(i);
                requireEq(ctors[i]->getLinkName(), loadedCtors[i]->getLinkName(), ctorWhat + ": link name");
                require(ctors[i]->getAccessModifier() == loadedCtors[i]->getAccessModifier(), ctorWhat + ": access");
                requireEq(ctors[i]->getDeclaringClassName(), loadedCtors[i]->getDeclaringClassName(),
                          ctorWhat + ": declaring class");
            }
            for (const auto& [name, field] : expected.getInstanceFields())
            {
                auto loaded = actual.getField(name);
                require(loaded != nullptr, what + "." + name + " field missing");
                requireEq(field->getDeclaringClassName(), loaded->getDeclaringClassName(),
                          what + "." + name + ": declaring class");
            }
        }

        // The source registration says what the comparisons below compare.
        void requireSourceFacts(const environment::Environment& source)
        {
            auto job = source.findClass("Job");
            require(job->findInstanceMethod("run", 0)->getIsAsync(), "source: Job.run is async");
            requireEq("U:Base;", typeParameterText(job->findInstanceMethod("pick", 1)->getGenericTypeParameters()),
                      "source: Job.pick type parameters");
            requireEq("Job::pick/U", job->findInstanceMethod("pick", 1)->getLinkName(), "source: Job.pick link name");
            requireEq("Base", job->getFieldInHierarchy("id")->getDeclaringClassName(), "source: Job.id declared by");
            require(source.findClass("Pair")->findInstanceMethod("equals", 1)->isSynthetic(),
                    "source: Pair.equals is synthetic");
            requireEq("T:Measured;", typeParameterText(source.findClass("Ranked")->getGenericParameters()),
                      "source: Ranked type parameters");
            require(source.findClass("Ranked")->findConstructor(1)->getAccessModifier() == ast::AccessModifier::PROTECTED,
                    "source: Ranked's constructor is protected");
            requireEq("Ranked::first$static", source.findClass("Ranked")->findStaticMethod("first", 0)->getLinkName(),
                      "source: Ranked::first link name");
            requireEq("Base::<init>/int", source.findClass("Base")->findConstructor(1)->getLinkName(),
                      "source: Base constructor link name");
            require(source.findClass("Secret")->getVisibility() == ast::VisibilityModifier::PRIVATE,
                    "source: Secret is private");
        }

        void requireInterfaceFacts(const environment::Environment& source, const environment::Environment& loaded,
                                   const std::string& loader, bool withAnnotations)
        {
            auto expected = source.findInterface("Shape");
            auto actual = loaded.findInterface("Shape");
            require(expected && actual, loader + ": Shape not registered");
            requireEq("S:Measured;", typeParameterText(expected->getGenericParameters()), "source: Shape type parameters");
            requireEq(typeParameterText(expected->getGenericParameters()),
                      typeParameterText(actual->getGenericParameters()), loader + ": Shape type parameters");
            requireEq("U:Base;", typeParameterText(expected->findMethod("tagWith", 1)->genericParameters),
                      "source: Shape.tagWith type parameters");
            requireEq(typeParameterText(expected->findMethod("tagWith", 1)->genericParameters),
                      typeParameterText(actual->findMethod("tagWith", 1)->genericParameters),
                      loader + ": Shape.tagWith type parameters");
            require(expected->hasAnnotation("Tagged"), "source: Shape is @Tagged");
            if (withAnnotations)
            {
                auto tagged = actual->getAnnotation("Tagged");
                require(tagged != nullptr, loader + ": Shape's @Tagged");
                const auto* label = tagged->getTypedParameter("label");
                require(label != nullptr && label->asString() == "shape", loader + ": @Tagged(label = \"shape\")");
            }
        }

        void requireLoadedFacts(const environment::Environment& source, const environment::Environment& loaded,
                                const std::string& loader, bool withAnnotations)
        {
            for (const char* name : {"Base", "Ranked", "Job", "Pair", "Secret"})
            {
                auto expected = source.findClass(name);
                auto actual = loaded.findClass(name);
                require(expected && actual, loader + ": " + name + " not registered");
                require(expected->getVisibility() == actual->getVisibility(), loader + ": " + name + " visibility");
                requireEq(typeParameterText(expected->getGenericParameters()),
                          typeParameterText(actual->getGenericParameters()), loader + ": " + name + " type parameters");
                requireSameMembers(*expected, *actual, loader + ": " + name);
            }
            requireSameMethod(*source.findClass("Pair")->findInstanceMethod("equals", 1),
                              *loaded.findClass("Pair")->findInstanceMethod("equals", 1), loader + ": Pair.equals");
            requireEq("Base", loaded.findClass("Job")->getFieldInHierarchy("id")->getDeclaringClassName(),
                      loader + ": Job.id declared by");
            requireInterfaceFacts(source, loaded, loader, withAnnotations);
        }

        // The error text deserializing `bytes` gives, or "" when it loads.
        template <typename Load>
        std::string loadError(const std::string& bytes, Load load)
        {
            std::istringstream in(bytes);
            try
            {
                load(in);
            }
            catch (const std::exception& e)
            {
                return e.what();
            }
            return "";
        }

        std::string withVersion(std::string bytes, size_t offset, uint32_t version)
        {
            std::memcpy(&bytes[offset], &version, sizeof(version));
            return bytes;
        }
    }

    void LibraryTestSuite::setupFormatV19Tests()
    {
        addCallbackTest("MYT-545 v19 metadata round-trips through serialization",
            "",
            [](ScriptAPI&) {
                BytecodeProgram prog;
                BytecodeProgram::ClassMetadata classMeta;
                classMeta.name = "Ranked";
                classMeta.isAbstract = classMeta.isFinal = classMeta.isValueClass = false;
                classMeta.genericParameters = {"T"};
                classMeta.genericParameterBounds = {{"Measured"}};
                classMeta.visibility = static_cast<uint8_t>(ast::VisibilityModifier::PRIVATE);
                BytecodeProgram::MethodMetadata method;
                method.name = "pick";
                method.returnType = "U";
                method.isStatic = method.isFinal = method.isPrivate = method.isProtected = method.isAbstract = false;
                method.startOffset = 0;
                method.isAsync = true;
                method.isSynthetic = true;
                method.typeParameters = {"U", "V"};
                method.typeParameterBounds = {{"Base"}, {}};
                method.linkName = "Ranked::pick/U";
                classMeta.instanceMethods.push_back(method);
                BytecodeProgram::ConstructorMetadata ctor;
                ctor.startOffset = 0;
                ctor.linkName = "Ranked::<init>/int";
                classMeta.constructors.push_back(ctor);
                prog.registerClass(classMeta);

                BytecodeProgram::InterfaceMetadata iface;
                iface.name = "Shape";
                iface.genericParameters = {"S"};
                iface.genericParameterBounds = {{"Measured"}};
                BytecodeProgram::AnnotationData tagged;
                tagged.name = "Tagged";
                iface.annotations.push_back(tagged);
                BytecodeProgram::InterfaceMethodSignature sig;
                sig.name = "tagWith";
                sig.returnType = "U";
                sig.genericTypeParameters = {"U"};
                sig.genericTypeParameterBounds = {{"Base"}};
                iface.methods.push_back(sig);
                prog.addInterface(iface);
                BytecodeProgram::FunctionMetadata function{};  // MYT-752: v23
                function.genericTypeParameters = {"T", "U"};
                function.genericTypeParameterBounds = {{"Measured", "Base"}, {}};
                prog.registerFunction("rank", function);
                prog.setEntryPoint(0);
                prog.emit(vm::bytecode::OpCode::RETURN);

                std::stringstream ss;
                prog.serialize(ss);
                auto back = BytecodeProgram::deserialize(ss);

                const auto& loaded = back.getClasses().at(0);
                require(loaded.visibility == classMeta.visibility, "class visibility");
                require(loaded.genericParameterBounds == classMeta.genericParameterBounds, "class type-parameter bounds");
                const auto& loadedMethod = loaded.instanceMethods.at(0);
                require(loadedMethod.isAsync && loadedMethod.isSynthetic, "method async and synthetic flags");
                require(loadedMethod.typeParameters == method.typeParameters, "method type parameters");
                require(loadedMethod.typeParameterBounds == method.typeParameterBounds, "method type-parameter bounds");
                requireEq(method.linkName, loadedMethod.linkName, "method link name");
                requireEq(ctor.linkName, loaded.constructors.at(0).linkName, "constructor link name");
                const auto& loadedIface = back.getInterfaces().at(0);
                require(loadedIface.genericParameterBounds == iface.genericParameterBounds, "interface bounds");
                require(loadedIface.annotations.size() == 1 && loadedIface.annotations[0].name == "Tagged",
                        "interface annotations");
                require(loadedIface.methods.at(0).genericTypeParameterBounds == sig.genericTypeParameterBounds,
                        "interface method bounds");
                require(back.getFunction("rank")->genericTypeParameterBounds == function.genericTypeParameterBounds,
                        "function type-parameter bounds");
            });

        addCallbackTest("MYT-545 format fixture probe from source",
            kSource,
            [](ScriptAPI& api) {
                auto result = api.callFunction("probe");
                require(value::isInt(result) && value::asInt(result) == kProbe, "probe() from source");
                requireSourceFacts(*api.getEnvironment());
            });

        addCallbackTest("MYT-545 classes loaded from .mtc have the facts of source",
            kSource,
            [](ScriptAPI& api) {
                CompiledFixture fixture;
                ScriptInterpreter fromBytecode;
                fromBytecode.loadCompiledBytecode(fixture.mtcPath);
                auto result = fromBytecode.callFunction("probe");
                require(value::isInt(result) && value::asInt(result) == kProbe, "probe() from .mtc");
                requireLoadedFacts(*api.getEnvironment(), *fromBytecode.getEnvironment(), ".mtc", true);
            });

        addCallbackTest("MYT-545 library stubs have the facts of source",
            kSource,
            [](ScriptAPI& api) {
                CompiledFixture fixture;
                project::mtclib::MtcLibProgram library;
                library.bytecodeProgram = fixture.program();
                environment::EnvironmentBuilder envBuilder;
                auto stubs = envBuilder.build();
                project::mtclib::LibrarySymbolProvider::registerLibrarySymbols(library, stubs);
                // Stubs carry no annotations (as for classes): compile-time only.
                requireLoadedFacts(*api.getEnvironment(), *stubs, ".mtcLib stubs", false);
                requireEq("U:Base;V:;",
                          typeParameterText(stubs->getFunctionRegistry()->findFunction("chosen")->getGenericTypeParameters()),
                          ".mtcLib stubs: chosen type parameters");
            });

        addCallbackTest("MYT-752 a compiled function keeps the bounds of its type parameters",
            "",
            [](ScriptAPI&) {
                const std::vector<std::vector<std::string>> expected{{"Base"}, {}};
                const auto program = CompiledFixture().program();
                for (const char* name : {"chosen", "Job::pick/U"})
                {
                    const auto* function = program.getFunction(name);
                    require(function != nullptr, std::string(name) + " is not in the .mtc");
                    require(function->genericTypeParameterBounds.at(0) == expected.at(0), std::string(name) + ": bounds");
                }
                require(program.getFunction("chosen")->genericTypeParameterBounds == expected, "chosen: bounds");
            });

        addCallbackTest("MYT-545 link names identify the compiled functions",
            "",
            [](ScriptAPI&) {
                CompiledFixture fixture;
                const auto program = fixture.program();
                size_t checked = 0;
                for (const auto& classMeta : program.getClasses())
                {
                    for (const auto* methods : {&classMeta.instanceMethods, &classMeta.staticMethods})
                    {
                        for (const auto& method : *methods)
                        {
                            if (method.isAbstract) continue;
                            const std::string what = classMeta.name + "." + method.name;
                            const auto* fn = program.getFunction(method.linkName);
                            require(fn != nullptr, what + ": no function named '" + method.linkName + "'");
                            require(fn->isAsync == method.isAsync, what + ": async flag differs from its function");
                            ++checked;
                        }
                    }
                    for (const auto& ctor : classMeta.constructors)
                    {
                        require(program.getFunction(ctor.linkName) != nullptr,
                                classMeta.name + ": no constructor function named '" + ctor.linkName + "'");
                        ++checked;
                    }
                }
                // Base 2, Ranked 2, Job 3, Pair 2 (constructor, synthesized
                // equals), Secret 1 (implicit constructor), at least.
                require(checked >= 10, "too few members checked: " + std::to_string(checked));
            });

        addCallbackTest("MYT-545 an older or newer .mtc is rejected",
            "",
            [](ScriptAPI&) {
                BytecodeProgram prog;
                prog.setEntryPoint(0);
                prog.emit(vm::bytecode::OpCode::RETURN);
                std::stringstream ss;
                prog.serialize(ss);
                const std::string bytes = ss.str();
                uint32_t written = 0;
                std::memcpy(&written, bytes.data() + 4, sizeof(written));
                // MYT-749, MYT-750, MYT-752, MYT-757: format v23 (MYT-482 moves to v24).
                require(written == vm::bytecode::BYTECODE_FORMAT_VERSION && written == 23,
                        "the writer records version 23, got " + std::to_string(written));

                auto load = [](std::istream& in) { BytecodeProgram::deserialize(in); };
                for (uint32_t old : {uint32_t{14}, uint32_t{18}, uint32_t{19}, uint32_t{20}, uint32_t{21}, uint32_t{22}})
                {
                    const std::string error = loadError(withVersion(bytes, 4, old), load);
                    require(error.find("recompile from source") != std::string::npos,
                            "version " + std::to_string(old) + ": expected the recompile message, got '" + error + "'");
                }
                const uint32_t next = vm::bytecode::BYTECODE_FORMAT_VERSION + 1;
                const std::string newer = loadError(withVersion(bytes, 4, next), load);
                require(newer.find("upgrade the interpreter") != std::string::npos,
                        "version " + std::to_string(next) + ": expected the upgrade message, got '" + newer + "'");
                require(loadError(bytes, load).empty(), "the current version loads");
            });

        addCallbackTest("MYT-757 a .mtc keeps the libraries it was compiled with",
            "",
            [](ScriptAPI&) {
                BytecodeProgram prog;
                prog.emit(vm::bytecode::OpCode::RETURN);
                prog.setLibraries({{"Basis", "1.0.0", 7}, {"@scope/cells", "", UINT64_MAX}});
                std::stringstream ss;
                prog.serialize(ss);
                const BytecodeProgram loaded = BytecodeProgram::deserialize(ss);
                const auto& libraries = loaded.getLibraries();
                require(libraries.size() == 2 && libraries[0].name == "Basis" && libraries[0].version == "1.0.0" &&
                            libraries[0].sourceHash == 7 && libraries[1].name == "@scope/cells" &&
                            libraries[1].version.empty() && libraries[1].sourceHash == UINT64_MAX,
                        "the libraries changed on the way through the file");
            });

        addCallbackTest("MYT-545 an .mtcLib with an older bytecode payload is rejected",
            "",
            [](ScriptAPI&) {
                project::mtclib::MtcLibProgram lib;
                lib.bytecodeProgram.setEntryPoint(0);
                lib.bytecodeProgram.emit(vm::bytecode::OpCode::RETURN);
                std::stringstream ss;
                project::mtclib::MtcLibSerializer::serialize(lib, ss);
                const std::string bytes = ss.str();
                // The embedded program starts with its magic, 0x4D545950 ("PYTM" in memory).
                const size_t payload = bytes.find("PYTM");
                require(payload != std::string::npos, "embedded bytecode magic not found");

                auto load = [](std::istream& in) { project::mtclib::MtcLibSerializer::deserialize(in); };
                const std::string error = loadError(withVersion(bytes, payload + 4, 19), load);
                require(error.find("recompile from source") != std::string::npos,
                        "expected the recompile message, got '" + error + "'");
                require(loadError(bytes, load).empty(), "the current version loads");
            });
    }
}
