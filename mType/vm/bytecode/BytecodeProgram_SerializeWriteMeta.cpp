#include "BytecodeProgram.hpp"
#include "BytecodeIOHelper.hpp"

// The metadata half of BytecodeProgram::serialize: annotations, classes,
// annotation declarations and interfaces. The format version and the rest of
// the writer are in BytecodeProgram_SerializeWrite.cpp.
namespace vm::bytecode
{
    void BytecodeProgram::writeAnnotationList(std::ostream& out, const std::vector<AnnotationData>& list) {
        size_t count = list.size();
        out.write(reinterpret_cast<const char*>(&count), sizeof(count));
        for (const auto& annot : list) {
            BytecodeIOHelper::writeString(out, annot.name);
            int line   = annot.location.getLine();
            int column = annot.location.getColumn();
            out.write(reinterpret_cast<const char*>(&line),   sizeof(line));
            out.write(reinterpret_cast<const char*>(&column), sizeof(column));
            BytecodeIOHelper::writeString(out, annot.location.getFilename());
            size_t argCount = annot.typedArguments.size();
            out.write(reinterpret_cast<const char*>(&argCount), sizeof(argCount));
            for (const auto& arg : annot.typedArguments) {
                BytecodeIOHelper::writeString(out, arg.key);
                BytecodeIOHelper::writePrimitive(out, arg.valueType);
                BytecodeIOHelper::writePrimitive(out, arg.intVal);
                BytecodeIOHelper::writePrimitive(out, arg.floatVal);
                BytecodeIOHelper::writePrimitive(out, arg.boolVal);
                BytecodeIOHelper::writeString(out, arg.stringVal);
                BytecodeIOHelper::writeStringVector(out, arg.arrayVal);
                BytecodeIOHelper::writePrimitiveVector(out, arg.intArrayVal);
                BytecodeIOHelper::writePrimitiveVector(out, arg.floatArrayVal);
                BytecodeIOHelper::writePrimitiveVector(out, arg.boolArrayVal);
                BytecodeIOHelper::writeStringVector(out, arg.stringArrayVal);
            }
        }
    }

    void BytecodeProgram::writeFieldMetadata(std::ostream& out, const FieldMetadata& field) const {
        BytecodeIOHelper::writeString(out, field.name);
        BytecodeIOHelper::writeString(out, field.type);
        BytecodeIOHelper::writePrimitive(out, field.isStatic);
        BytecodeIOHelper::writePrimitive(out, field.isFinal);
        BytecodeIOHelper::writePrimitive(out, field.isPrivate);
        BytecodeIOHelper::writePrimitive(out, field.isProtected);
        writeAnnotationList(out, field.annotations);
        BytecodeIOHelper::writePrimitive(out, field.nullability);  // v16
    }

    void BytecodeProgram::writeMethodMetadata(std::ostream& out, const MethodMetadata& method) const {
        BytecodeIOHelper::writeString(out, method.name);
        BytecodeIOHelper::writeString(out, method.returnType);
        BytecodeIOHelper::writeStringVector(out, method.parameterTypes);
        BytecodeIOHelper::writeStringVector(out, method.parameterNames);
        BytecodeIOHelper::writePrimitive(out, method.isStatic);
        BytecodeIOHelper::writePrimitive(out, method.isFinal);
        BytecodeIOHelper::writePrimitive(out, method.isPrivate);
        BytecodeIOHelper::writePrimitive(out, method.isProtected);
        BytecodeIOHelper::writePrimitive(out, method.isAbstract);
        BytecodeIOHelper::writePrimitive(out, method.startOffset);
        writeAnnotationList(out, method.annotations);
        // MYT-110: per-parameter annotations, parallel to parameterNames.
        size_t paramCount = method.parameterNames.size();
        out.write(reinterpret_cast<const char*>(&paramCount), sizeof(paramCount));
        for (size_t i = 0; i < paramCount; ++i) {
            const std::vector<AnnotationData>& list =
                (i < method.parameterAnnotations.size())
                ? method.parameterAnnotations[i]
                : std::vector<AnnotationData>{};
            writeAnnotationList(out, list);
        }
        BytecodeIOHelper::writePrimitive(out, method.returnNullable);  // v16
        BytecodeIOHelper::writePrimitiveVector(out, method.parameterNullable);  // v17
        BytecodeIOHelper::writePrimitive(out, method.mutatesThis);  // v18
        // v19 (MYT-545): async, synthetic, type parameters with bounds, link name.
        BytecodeIOHelper::writePrimitive(out, method.isAsync);
        BytecodeIOHelper::writePrimitive(out, method.isSynthetic);
        BytecodeIOHelper::writeStringVector(out, method.typeParameters);
        BytecodeIOHelper::writeStringVectorList(out, method.typeParameterBounds);
        BytecodeIOHelper::writeString(out, method.linkName);
    }

    void BytecodeProgram::writeConstructorMetadata(std::ostream& out, const ConstructorMetadata& ctor) const {
        BytecodeIOHelper::writeStringVector(out, ctor.parameterTypes);
        BytecodeIOHelper::writeStringVector(out, ctor.parameterNames);
        BytecodeIOHelper::writePrimitive(out, ctor.startOffset);
        writeAnnotationList(out, ctor.annotations);
        // MYT-110: per-parameter annotations, parallel to parameterNames.
        size_t paramCount = ctor.parameterNames.size();
        out.write(reinterpret_cast<const char*>(&paramCount), sizeof(paramCount));
        for (size_t i = 0; i < paramCount; ++i) {
            const std::vector<AnnotationData>& list =
                (i < ctor.parameterAnnotations.size())
                ? ctor.parameterAnnotations[i]
                : std::vector<AnnotationData>{};
            writeAnnotationList(out, list);
        }
        // v16: access and the trivial-constructor copies.
        BytecodeIOHelper::writePrimitive(out, ctor.access);
        BytecodeIOHelper::writePrimitive(out, ctor.trivial);
        size_t copyCount = ctor.trivialAssignments.size();
        out.write(reinterpret_cast<const char*>(&copyCount), sizeof(copyCount));
        for (const auto& [fieldName, parameterIndex] : ctor.trivialAssignments) {
            BytecodeIOHelper::writeString(out, fieldName);
            BytecodeIOHelper::writePrimitive(out, parameterIndex);
        }
        BytecodeIOHelper::writeString(out, ctor.linkName);  // v19 (MYT-545)
    }

    void BytecodeProgram::writeClassMetadata(std::ostream& out, const ClassMetadata& classMeta) const {
        BytecodeIOHelper::writeString(out, classMeta.name);
        BytecodeIOHelper::writeString(out, classMeta.parentClassName);
        BytecodeIOHelper::writeStringVector(out, classMeta.implementedInterfaces);
        BytecodeIOHelper::writeStringVector(out, classMeta.genericParameters);

        BytecodeIOHelper::writePrimitive(out, classMeta.isAbstract);
        BytecodeIOHelper::writePrimitive(out, classMeta.isFinal);
        BytecodeIOHelper::writePrimitive(out, classMeta.isValueClass);

        // MYT-108 typed-args annotations.
        writeAnnotationList(out, classMeta.annotations);

        size_t fieldCount = classMeta.instanceFields.size();
        out.write(reinterpret_cast<const char*>(&fieldCount), sizeof(fieldCount));
        for (const auto& field : classMeta.instanceFields) {
            writeFieldMetadata(out, field);
        }

        fieldCount = classMeta.staticFields.size();
        out.write(reinterpret_cast<const char*>(&fieldCount), sizeof(fieldCount));
        for (const auto& field : classMeta.staticFields) {
            writeFieldMetadata(out, field);
        }

        size_t methodCount = classMeta.instanceMethods.size();
        out.write(reinterpret_cast<const char*>(&methodCount), sizeof(methodCount));
        for (const auto& method : classMeta.instanceMethods) {
            writeMethodMetadata(out, method);
        }

        methodCount = classMeta.staticMethods.size();
        out.write(reinterpret_cast<const char*>(&methodCount), sizeof(methodCount));
        for (const auto& method : classMeta.staticMethods) {
            writeMethodMetadata(out, method);
        }

        size_t ctorCount = classMeta.constructors.size();
        out.write(reinterpret_cast<const char*>(&ctorCount), sizeof(ctorCount));
        for (const auto& ctor : classMeta.constructors) {
            writeConstructorMetadata(out, ctor);
        }

        // v19 (MYT-545): visibility and generic-parameter bounds.
        BytecodeIOHelper::writePrimitive(out, classMeta.visibility);
        BytecodeIOHelper::writeStringVectorList(out, classMeta.genericParameterBounds);
        BytecodeIOHelper::writePrimitive(out, classMeta.codeFingerprint);  // v22 (MYT-737)
    }

    void BytecodeProgram::writeClasses(std::ostream& out) const {
        size_t count = classes.size();
        out.write(reinterpret_cast<const char*>(&count), sizeof(count));

        for (const auto& classMeta : classes) {
            writeClassMetadata(out, classMeta);
        }
    }

    void BytecodeProgram::writeAnnotationDeclarations(std::ostream& out) const {
        size_t declCount = annotationDeclarations.size();
        out.write(reinterpret_cast<const char*>(&declCount), sizeof(declCount));
        for (const auto& decl : annotationDeclarations) {
            BytecodeIOHelper::writeString(out, decl.name);
            size_t paramCount = decl.params.size();
            out.write(reinterpret_cast<const char*>(&paramCount), sizeof(paramCount));
            for (const auto& p : decl.params) {
                BytecodeIOHelper::writeString(out, p.name);
                BytecodeIOHelper::writePrimitive(out, p.declaredType);
                BytecodeIOHelper::writePrimitive(out, p.nullable);
                BytecodeIOHelper::writePrimitive(out, p.isArray);
                BytecodeIOHelper::writePrimitive(out, p.hasDefault);
                if (p.hasDefault) {
                    BytecodeIOHelper::writePrimitive(out, p.defaultValueType);
                    BytecodeIOHelper::writePrimitive(out, p.defaultInt);
                    BytecodeIOHelper::writePrimitive(out, p.defaultFloat);
                    BytecodeIOHelper::writePrimitive(out, p.defaultBool);
                    BytecodeIOHelper::writeString(out, p.defaultString);
                    BytecodeIOHelper::writeStringVector(out, p.defaultStringArray);
                    BytecodeIOHelper::writePrimitiveVector(out, p.defaultIntArray);
                    BytecodeIOHelper::writePrimitiveVector(out, p.defaultFloatArray);
                    BytecodeIOHelper::writePrimitiveVector(out, p.defaultBoolArray);
                    BytecodeIOHelper::writeStringVector(out, p.defaultTextArray);
                }
            }
            // MYT-109 (.mtc v6+): meta-annotations on the annotation declaration.
            writeAnnotationList(out, decl.metaAnnotations);
        }
    }

    void BytecodeProgram::writeInterfaceMethodSignature(std::ostream& out, const InterfaceMethodSignature& sig) const {
        BytecodeIOHelper::writeString(out, sig.name);
        BytecodeIOHelper::writeString(out, sig.returnType);
        BytecodeIOHelper::writeStringVector(out, sig.parameterTypes);
        BytecodeIOHelper::writeStringVector(out, sig.parameterNames);
        BytecodeIOHelper::writeStringVector(out, sig.genericTypeParameters);
        BytecodeIOHelper::writePrimitive(out, sig.returnNullable);  // v16
        BytecodeIOHelper::writePrimitiveVector(out, sig.parameterNullable);  // v17
        BytecodeIOHelper::writeStringVectorList(out, sig.genericTypeParameterBounds);  // v19
        // v20 (MYT-651): async, the method's annotations, then one list per
        // parameter (parallel to parameterNames, padded with empty lists).
        BytecodeIOHelper::writePrimitive(out, sig.isAsync);
        writeAnnotationList(out, sig.annotations);
        size_t paramCount = sig.parameterNames.size();
        out.write(reinterpret_cast<const char*>(&paramCount), sizeof(paramCount));
        static const std::vector<AnnotationData> none;
        for (size_t i = 0; i < paramCount; ++i) {
            writeAnnotationList(out, i < sig.parameterAnnotations.size() ? sig.parameterAnnotations[i] : none);
        }
    }

    void BytecodeProgram::writeInterfaceMetadata(std::ostream& out, const InterfaceMetadata& meta) const {
        BytecodeIOHelper::writeString(out, meta.name);
        BytecodeIOHelper::writeStringVector(out, meta.genericParameters);
        BytecodeIOHelper::writeStringVector(out, meta.extendsInterfaces);
        BytecodeIOHelper::writePrimitive(out, meta.isFinal);

        size_t methodCount = meta.methods.size();
        out.write(reinterpret_cast<const char*>(&methodCount), sizeof(methodCount));
        for (const auto& method : meta.methods) {
            writeInterfaceMethodSignature(out, method);
        }

        // v19 (MYT-545): annotations and generic-parameter bounds.
        writeAnnotationList(out, meta.annotations);
        BytecodeIOHelper::writeStringVectorList(out, meta.genericParameterBounds);
        BytecodeIOHelper::writeString(out, meta.sourceFile);  // v23 (MYT-757)
    }

    void BytecodeProgram::writeInterfaces(std::ostream& out) const {
        size_t count = interfaces.size();
        out.write(reinterpret_cast<const char*>(&count), sizeof(count));
        for (const auto& iface : interfaces) {
            writeInterfaceMetadata(out, iface);
        }
    }
}
