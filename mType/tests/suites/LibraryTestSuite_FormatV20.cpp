#include "LibraryTestSuite.hpp"
#include <cstdint>
#include <sstream>
#include <stdexcept>
#include <string>
#include "../../ast/nodes/annotations/TypedAnnotationValue.hpp"
#include "../../services/ScriptAPI.hpp"
#include "../../vm/bytecode/BytecodeProgram.hpp"

// MYT-651: format v20 records an interface method's async flag, its own
// annotations and each parameter's annotations (one list per parameter,
// padded with empty lists). The load paths are covered end to end by the
// reflection parity suite (corpus RpWorker) and the .mtc round trips of
// ReflectionTestSuite::setupMyt651Tests.
namespace tests::testSuite
{
    using namespace testFramework;
    using namespace services;

    namespace
    {
        using vm::bytecode::BytecodeProgram;

        void require(bool cond, const std::string& msg)
        {
            if (!cond) throw std::runtime_error(msg);
        }

        BytecodeProgram::AnnotationData annotation(const std::string& name, const std::string& label = "")
        {
            BytecodeProgram::AnnotationData data;
            data.name = name;
            if (!label.empty())
            {
                BytecodeProgram::TypedAnnotationArg arg;
                arg.key = "label";
                arg.valueType = static_cast<uint8_t>(ast::nodes::annotations::AnnotationValueType::STRING);
                arg.stringVal = label;
                data.typedArguments.push_back(arg);
            }
            return data;
        }

        std::string names(const std::vector<BytecodeProgram::AnnotationData>& list)
        {
            std::string text;
            for (const auto& data : list)
            {
                text += data.name + ";";
            }
            return text;
        }
    }

    void LibraryTestSuite::setupFormatV20Tests()
    {
        addCallbackTest("MYT-651 v20 interface method facts round-trip through serialization",
            "",
            [](ScriptAPI&) {
                BytecodeProgram::InterfaceMethodSignature work;
                work.name = "work";
                work.returnType = "int";
                work.parameterTypes = {"int", "string"};
                work.parameterNames = {"n", "plain"};
                work.parameterNullable = {false, false};
                work.annotations = {annotation("Tag", "work")};
                // One list for two parameters: the writer pads the second.
                work.parameterAnnotations = {{annotation("Tag", "count"), annotation("Marker")}};

                BytecodeProgram::InterfaceMethodSignature later;
                later.name = "later";
                later.returnType = "Promise<Done>";
                later.isAsync = true;
                later.annotations = {annotation("Marker")};

                BytecodeProgram::InterfaceMetadata iface;
                iface.name = "Worker";
                iface.methods = {work, later};
                BytecodeProgram prog;
                prog.addInterface(iface);
                prog.setEntryPoint(0);
                prog.emit(vm::bytecode::OpCode::RETURN);

                std::stringstream ss;
                prog.serialize(ss);
                auto back = BytecodeProgram::deserialize(ss);

                const auto& methods = back.getInterfaces().at(0).methods;
                require(methods.size() == 2, "two interface methods");
                const auto& loadedWork = methods[0];
                const auto& loadedLater = methods[1];
                require(!loadedWork.isAsync && loadedLater.isAsync, "the async flags");
                require(names(loadedWork.annotations) == "Tag;", "work's annotations: " + names(loadedWork.annotations));
                require(loadedWork.annotations[0].typedArguments.size() == 1 &&
                        loadedWork.annotations[0].typedArguments[0].stringVal == "work",
                        "work's annotation argument");
                require(loadedWork.parameterAnnotations.size() == 2, "one annotation list per parameter");
                require(names(loadedWork.parameterAnnotations[0]) == "Tag;Marker;",
                        "n's annotations: " + names(loadedWork.parameterAnnotations[0]));
                require(loadedWork.parameterAnnotations[0][0].typedArguments.at(0).stringVal == "count",
                        "n's annotation argument");
                require(loadedWork.parameterAnnotations[1].empty(), "plain has no annotations (padded)");
                require(names(loadedLater.annotations) == "Marker;", "later's annotations");
                require(loadedLater.parameterAnnotations.empty(), "later has no parameters");
            });
    }
}
