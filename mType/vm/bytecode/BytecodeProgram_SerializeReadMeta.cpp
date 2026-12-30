#include "BytecodeProgram.hpp"
#include "BytecodeReader.hpp"
#include "../../ast/AccessModifier.hpp"
#include "../../ast/VisibilityModifier.hpp"
#include "../../ast/nodes/annotations/TypedAnnotationValue.hpp"
#include "../../constants/SecurityConstants.hpp"
#include "../../environment/registry/FieldDefinition.hpp"
#include <cstdint>
#include <utility>

namespace vm::bytecode
{
    namespace
    {
        namespace limits = constants::security;
        using Program = BytecodeProgram;
        using ast::nodes::annotations::AnnotationValueType;
        using AnnotationLists = std::vector<std::vector<Program::AnnotationData>>;

        // Every record starts with a name, so it has at least the bytes of a size.
        constexpr size_t RECORD_BYTES = sizeof(size_t);

        template <typename Enum>
        uint8_t readEnum(BytecodeReader& in, Enum last, const char* what) {
            return in.enumeration(static_cast<uint8_t>(last), what);
        }

        void readAnnotationArg(BytecodeReader& in, Program::TypedAnnotationArg& arg) {
            arg.key = in.string();
            arg.valueType = readEnum(in, AnnotationValueType::STRING_ARRAY, "annotation value type");
            arg.intVal = in.primitive<int64_t>();
            arg.floatVal = in.primitive<double>();
            arg.boolVal = in.primitive<bool>();
            arg.stringVal = in.string();
            arg.arrayVal = in.stringVector();
            arg.intArrayVal = in.primitiveVector<int64_t>();
            arg.floatArrayVal = in.primitiveVector<double>();
            arg.boolArrayVal = in.primitiveVector<bool>();
            arg.stringArrayVal = in.stringVector();
        }

        void readAnnotationList(BytecodeReader& in, std::vector<Program::AnnotationData>& list) {
            constexpr size_t MAX_ANNOTATIONS_PER_HOST = 4096;
            constexpr size_t MAX_ARGS_PER_ANNOTATION = 256;
            list.resize(in.count(MAX_ANNOTATIONS_PER_HOST, "annotations", RECORD_BYTES));
            for (auto& annotation : list) {
                annotation.name = in.string();
                annotation.location.setLine(in.primitive<int>());
                annotation.location.setColumn(in.primitive<int>());
                annotation.location.setFilename(in.string());
                annotation.typedArguments.resize(
                    in.count(MAX_ARGS_PER_ANNOTATION, "annotation arguments", RECORD_BYTES));
                for (auto& arg : annotation.typedArguments) {
                    readAnnotationArg(in, arg);
                }
            }
        }

        // MYT-110: the annotations of each parameter.
        void readParameterAnnotations(BytecodeReader& in, AnnotationLists& lists) {
            lists.resize(in.count(limits::MAX_PARAMETERS_PER_FUNCTION, "annotated parameters", RECORD_BYTES));
            for (auto& list : lists) {
                readAnnotationList(in, list);
            }
        }

        // See writeFunctionNames.
        void readFunctionNames(BytecodeReader& in, const std::string& key, Program::FunctionMetadata& func) {
            const uint8_t written = in.primitive<uint8_t>();
            func.name = (written & 1) ? in.string() : key;
            func.mangledName = (written & 2) ? in.string() : key;
        }
    }

    void BytecodeProgram::readExceptionTable(BytecodeReader& in, ExceptionTable& table) {
        const size_t count = in.count(limits::MAX_EXCEPTION_TABLE_ENTRIES, "exception handlers", RECORD_BYTES);
        for (size_t i = 0; i < count; ++i) {
            const size_t startIP = in.primitive<size_t>();
            const size_t endIP = in.primitive<size_t>();
            const size_t catchIP = in.primitive<size_t>();
            const size_t finallyIP = in.primitive<size_t>();
            const uint32_t nestingLevel = in.primitive<uint32_t>();
            const size_t catchVarSlot = in.primitive<size_t>();
            const std::string exceptionType = in.string();
            const std::string catchVarName = in.string();
            table.addEntry(ExceptionTableEntry(startIP, endIP, catchIP, finallyIP, exceptionType, nestingLevel,
                                               catchVarName, catchVarSlot));
        }
    }

    void BytecodeProgram::readFunctions(BytecodeReader& in) {
        const size_t count = in.count(limits::MAX_FUNCTION_COUNT, "functions", RECORD_BYTES);
        for (size_t i = 0; i < count; ++i) {
            const std::string name = in.string();
            FunctionMetadata func;
            readFunctionNames(in, name, func);
            func.startOffset = in.primitive<size_t>();
            func.instructionCount = in.primitive<size_t>();
            func.localCount = in.primitive<size_t>();
            func.parameterCount = in.primitive<size_t>();
            func.isStatic = in.primitive<bool>();
            func.isNative = in.primitive<bool>();
            func.returnType = in.string();
            func.parameterNames = in.stringVector();
            func.localVariableNames = in.stringVector();
            // MYT-611 (v16): parameter types, nullability, async flag and
            // type parameters.
            func.parameterTypes = in.stringVector();
            func.parameterNullable = in.primitiveVector<bool>();
            func.isAsync = in.primitive<bool>();
            func.genericTypeParameters = in.stringVector();
            func.genericTypeParameterBounds = in.stringVectorList(limits::MAX_PARAMETERS_PER_FUNCTION);  // MYT-752 (v23)
            readExceptionTable(in, func.exceptionTable);
            readAnnotationList(in, func.annotations);
            readParameterAnnotations(in, func.parameterAnnotations);
            registerFunction(name, func);
        }
        // A name that is there twice would shift the indices CALL_FAST uses.
        if (functionIndexToName.size() != count) {
            BytecodeReader::damaged("two of its functions have one name");
        }
    }

    namespace
    {
        void readField(BytecodeReader& in, Program::FieldMetadata& field) {
            field.name = in.string();
            field.type = in.string();
            field.isStatic = in.primitive<bool>();
            field.isFinal = in.primitive<bool>();
            field.isPrivate = in.primitive<bool>();
            field.isProtected = in.primitive<bool>();
            readAnnotationList(in, field.annotations);
            field.nullability = readEnum(in, runtimeTypes::klass::FieldNullability::NonNull, "nullability");  // v16
        }

        void readMethod(BytecodeReader& in, Program::MethodMetadata& method) {
            method.name = in.string();
            method.returnType = in.string();
            method.parameterTypes = in.stringVector();
            method.parameterNames = in.stringVector();
            method.isStatic = in.primitive<bool>();
            method.isFinal = in.primitive<bool>();
            method.isPrivate = in.primitive<bool>();
            method.isProtected = in.primitive<bool>();
            method.isAbstract = in.primitive<bool>();
            method.startOffset = in.primitive<size_t>();
            readAnnotationList(in, method.annotations);
            readParameterAnnotations(in, method.parameterAnnotations);
            method.returnNullable = in.primitive<bool>();  // v16
            method.parameterNullable = in.primitiveVector<bool>();  // v17
            method.mutatesThis = in.primitive<bool>();  // v18
            // v19 (MYT-545): async, synthetic, type parameters with bounds, link name.
            method.isAsync = in.primitive<bool>();
            method.isSynthetic = in.primitive<bool>();
            method.typeParameters = in.stringVector();
            method.typeParameterBounds = in.stringVectorList(limits::MAX_PARAMETERS_PER_FUNCTION);
            method.linkName = in.string();
        }

        void readConstructor(BytecodeReader& in, Program::ConstructorMetadata& ctor) {
            ctor.parameterTypes = in.stringVector();
            ctor.parameterNames = in.stringVector();
            ctor.startOffset = in.primitive<size_t>();
            readAnnotationList(in, ctor.annotations);
            readParameterAnnotations(in, ctor.parameterAnnotations);
            // v16: access and the trivial-constructor copies.
            ctor.access = readEnum(in, ast::AccessModifier::PROTECTED, "access modifier");
            ctor.trivial = in.primitive<bool>();
            // One copy per field at most in practice; no limit is named for fields.
            ctor.trivialAssignments.resize(
                in.count(limits::MAX_EXCEPTION_TABLE_ENTRIES, "constructor field copies", RECORD_BYTES));
            for (auto& [field, parameter] : ctor.trivialAssignments) {
                field = in.string();
                parameter = in.primitive<size_t>();
            }
            ctor.linkName = in.string();  // v19 (MYT-545)
        }

        // Reads a count and as many records.
        template <typename Record>
        void readRecords(BytecodeReader& in, std::vector<Record>& records, const char* what,
                         void (*readRecord)(BytecodeReader&, Record&)) {
            records.resize(in.count(limits::MAX_FUNCTION_COUNT, what, RECORD_BYTES));
            for (auto& record : records) {
                readRecord(in, record);
            }
        }

        void readClass(BytecodeReader& in, Program::ClassMetadata& classMeta) {
            classMeta.name = in.string();
            classMeta.parentClassName = in.string();
            classMeta.implementedInterfaces = in.stringVector();
            classMeta.genericParameters = in.stringVector();
            classMeta.isAbstract = in.primitive<bool>();
            classMeta.isFinal = in.primitive<bool>();
            classMeta.isValueClass = in.primitive<bool>();
            readAnnotationList(in, classMeta.annotations);
            readRecords(in, classMeta.instanceFields, "fields", readField);
            readRecords(in, classMeta.staticFields, "static fields", readField);
            readRecords(in, classMeta.instanceMethods, "methods", readMethod);
            readRecords(in, classMeta.staticMethods, "static methods", readMethod);
            readRecords(in, classMeta.constructors, "constructors", readConstructor);
            // v19 (MYT-545): visibility and generic-parameter bounds.
            classMeta.visibility = readEnum(in, ast::VisibilityModifier::PRIVATE, "visibility");
            classMeta.genericParameterBounds = in.stringVectorList(limits::MAX_PARAMETERS_PER_FUNCTION);
            classMeta.codeFingerprint = in.primitive<uint64_t>();  // v22 (MYT-737)
        }

        void readInterfaceMethod(BytecodeReader& in, Program::InterfaceMethodSignature& sig) {
            sig.name = in.string();
            sig.returnType = in.string();
            sig.parameterTypes = in.stringVector();
            sig.parameterNames = in.stringVector();
            sig.genericTypeParameters = in.stringVector();
            sig.returnNullable = in.primitive<bool>();  // v16
            sig.parameterNullable = in.primitiveVector<bool>();  // v17
            sig.genericTypeParameterBounds = in.stringVectorList(limits::MAX_PARAMETERS_PER_FUNCTION);  // v19
            // v20 (MYT-651): async, the method's annotations, per-parameter annotations.
            sig.isAsync = in.primitive<bool>();
            readAnnotationList(in, sig.annotations);
            readParameterAnnotations(in, sig.parameterAnnotations);
        }

        void readInterface(BytecodeReader& in, Program::InterfaceMetadata& meta) {
            meta.name = in.string();
            meta.genericParameters = in.stringVector();
            meta.extendsInterfaces = in.stringVector();
            meta.isFinal = in.primitive<bool>();
            readRecords(in, meta.methods, "interface methods", readInterfaceMethod);
            // v19 (MYT-545): annotations and generic-parameter bounds.
            readAnnotationList(in, meta.annotations);
            meta.genericParameterBounds = in.stringVectorList(limits::MAX_PARAMETERS_PER_FUNCTION);
            meta.sourceFile = in.string();  // v23 (MYT-757)
        }

        void readAnnotationParam(BytecodeReader& in, Program::AnnotationParamSchemaData& param) {
            param.name = in.string();
            param.declaredType = readEnum(in, AnnotationValueType::STRING_ARRAY, "annotation value type");
            param.nullable = in.primitive<bool>();
            param.isArray = in.primitive<bool>();
            param.hasDefault = in.primitive<bool>();
            if (!param.hasDefault) {
                return;
            }
            param.defaultValueType = readEnum(in, AnnotationValueType::STRING_ARRAY, "annotation value type");
            param.defaultInt = in.primitive<int64_t>();
            param.defaultFloat = in.primitive<double>();
            param.defaultBool = in.primitive<bool>();
            param.defaultString = in.string();
            param.defaultStringArray = in.stringVector();
            param.defaultIntArray = in.primitiveVector<int64_t>();
            param.defaultFloatArray = in.primitiveVector<double>();
            param.defaultBoolArray = in.primitiveVector<bool>();
            param.defaultTextArray = in.stringVector();
        }

        void readAnnotationDeclaration(BytecodeReader& in, Program::AnnotationDeclData& decl) {
            decl.name = in.string();
            readRecords(in, decl.params, "annotation parameters", readAnnotationParam);
            // MYT-109 (.mtc v6+): meta-annotations on the annotation declaration.
            readAnnotationList(in, decl.metaAnnotations);
        }
    }

    void BytecodeProgram::readClasses(BytecodeReader& in) {
        readRecords(in, classes, "classes", readClass);
    }

    void BytecodeProgram::readInterfaces(BytecodeReader& in) {
        readRecords(in, interfaces, "interfaces", readInterface);
    }

    void BytecodeProgram::readAnnotationDeclarations(BytecodeReader& in) {
        readRecords(in, annotationDeclarations, "annotation declarations", readAnnotationDeclaration);
    }
}
