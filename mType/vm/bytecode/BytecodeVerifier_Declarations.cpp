#include "BytecodeVerifier.hpp"
#include "BytecodeReader.hpp"
#include "../../constants/SecurityConstants.hpp"
#include <algorithm>

namespace vm::bytecode
{
    namespace
    {
        // Lists that say something of each entry of another one are as long as
        // it, or empty where there is nothing to say.
        template <typename... Lists>
        bool areParallel(size_t count, const Lists&... lists)
        {
            return ((lists.empty() || lists.size() == count) && ...);
        }

        [[noreturn]] void rejectDeclaration(const std::string& name)
        {
            BytecodeReader::damaged("the declaration of '" + name + "' does not fit together");
        }
    }

    void BytecodeVerifier::verifyDeclarations() const
    {
        for (const auto& [name, function] : program.getFunctions())
        {
            if (!areParallel(function.genericTypeParameters.size(), function.genericTypeParameterBounds))
            {
                rejectDeclaration(name);
            }
        }
        for (const auto& classMeta : program.getClasses())
        {
            verifyClass(classMeta);
        }
        for (const auto& interfaceMeta : program.getInterfaces())
        {
            verifyInterface(interfaceMeta);
        }
    }

    void BytecodeVerifier::verifyClass(const BytecodeProgram::ClassMetadata& classMeta) const
    {
        if (!areParallel(classMeta.genericParameters.size(), classMeta.genericParameterBounds))
        {
            rejectDeclaration(classMeta.name);
        }
        for (const auto* methods : {&classMeta.instanceMethods, &classMeta.staticMethods})
        {
            for (const auto& method : *methods)
            {
                verifyMethod(classMeta.name, method);
            }
        }
        for (const auto& ctor : classMeta.constructors)
        {
            verifyConstructor(classMeta.name, ctor);
        }
    }

    void BytecodeVerifier::verifyMethod(const std::string& className,
                                        const BytecodeProgram::MethodMetadata& method) const
    {
        const size_t parameters = method.parameterTypes.size();
        if (parameters > constants::security::MAX_PARAMETERS_PER_FUNCTION ||
            method.parameterNames.size() != parameters ||
            !areParallel(parameters, method.parameterNullable, method.parameterAnnotations) ||
            !areParallel(method.typeParameters.size(), method.typeParameterBounds))
        {
            rejectDeclaration(className + "::" + method.name);
        }
    }

    void BytecodeVerifier::verifyConstructor(const std::string& className,
                                             const BytecodeProgram::ConstructorMetadata& ctor) const
    {
        const size_t parameters = ctor.parameterTypes.size();
        // The names of functions and fields are looked up when they are used.
        const bool copiesParameters = std::all_of(ctor.trivialAssignments.begin(), ctor.trivialAssignments.end(),
                                                  [&](const auto& copy) { return copy.second < parameters; });
        if (parameters > constants::security::MAX_PARAMETERS_PER_FUNCTION || !copiesParameters ||
            ctor.parameterNames.size() != parameters || !areParallel(parameters, ctor.parameterAnnotations))
        {
            rejectDeclaration(className + "::<init>");
        }
    }

    void BytecodeVerifier::verifyInterface(const BytecodeProgram::InterfaceMetadata& meta) const
    {
        if (!areParallel(meta.genericParameters.size(), meta.genericParameterBounds))
        {
            rejectDeclaration(meta.name);
        }
        for (const auto& method : meta.methods)
        {
            const size_t parameters = method.parameterTypes.size();
            if (parameters > constants::security::MAX_PARAMETERS_PER_FUNCTION ||
                method.parameterNames.size() != parameters ||
                !areParallel(parameters, method.parameterNullable, method.parameterAnnotations) ||
                !areParallel(method.genericTypeParameters.size(), method.genericTypeParameterBounds))
            {
                rejectDeclaration(meta.name + "::" + method.name);
            }
        }
    }
}
