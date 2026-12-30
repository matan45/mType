#include "ReflectionNatives.hpp"
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>
#include "core/ProgramCatalog.hpp"
#include "core/ReflectionContext.hpp"
#include "../constants/StdlibContract.hpp"
#include "../environment/Environment.hpp"
#include "../environment/registry/NativeRegistry.hpp"
#include "../errors/RuntimeException.hpp"
#include "../value/NativeArray.hpp"
#include "../value/ValueShim.hpp"

// MYT-556: script-side discovery (lib/reflect's Library): the loaded
// libraries, their classes and interfaces, classes by annotation, and the
// library and source file of a class. Everything is read from the registries
// on each call (ProgramCatalog).
namespace reflection
{
    using namespace value;

    namespace
    {
        using NativeFn = environment::registry::NativeFunctionSignature;
        using EnvPtr = std::shared_ptr<environment::Environment>;

        std::string stringArg(const Value& arg, const char* native)
        {
            if (!isAnyString(arg)) throw errors::RuntimeException(std::string(native) + " requires a string");
            return std::string(asStringView(arg));
        }
    }

    Value ReflectionNatives::__reflect_getLoadedLibraries(void* userData, environment::NativeContext& ctx, std::span<const Value> args)
    {
        validateArgCount(args, 0, "__reflect_getLoadedLibraries");
        auto& context = ReflectionContext::of(userData, ctx);
        const auto names = ProgramCatalog::libraries(ctx.env);
        auto result = std::make_shared<NativeArray>(names.size(), ValueType::OBJECT,
                                                    constants::stdlib::reflect::LIBRARY);
        for (size_t i = 0; i < names.size(); ++i)
        {
            result->set(i, context.libraryMirror(ctx.env, names[i]));
        }
        return result;
    }

    Value ReflectionNatives::__reflect_getLibraryClasses(void* userData, environment::NativeContext& ctx, std::span<const Value> args)
    {
        validateArgCount(args, 1, "__reflect_getLibraryClasses");
        auto& context = ReflectionContext::of(userData, ctx);
        const std::string library = context.resolveLibrary(ctx.env, args[0]);
        std::vector<int64_t> ids;
        for (const auto& classDef : ProgramCatalog::classes(ctx.env, library))
        {
            ids.push_back(context.getOrCreateClassHandle(classDef));
        }
        return context.mirrorArray(ctx.env, toHandleArray(ids), HandleType::CLASS);
    }

    Value ReflectionNatives::__reflect_getLibraryInterfaces(void* userData, environment::NativeContext& ctx, std::span<const Value> args)
    {
        validateArgCount(args, 1, "__reflect_getLibraryInterfaces");
        auto& context = ReflectionContext::of(userData, ctx);
        const std::string library = context.resolveLibrary(ctx.env, args[0]);
        std::vector<int64_t> ids;
        for (const auto& iface : ProgramCatalog::interfaces(ctx.env, library))
        {
            ids.push_back(context.getOrCreateInterfaceHandle(iface));
        }
        return context.mirrorArray(ctx.env, toHandleArray(ids), HandleType::CLASS);
    }

    Value ReflectionNatives::__reflect_getLibraryClassesWithAnnotation(void* userData, environment::NativeContext& ctx, std::span<const Value> args)
    {
        validateArgCount(args, 2, "__reflect_getLibraryClassesWithAnnotation");
        auto& context = ReflectionContext::of(userData, ctx);
        const std::string library = context.resolveLibrary(ctx.env, args[0]);
        const std::string annotation = stringArg(args[1], "__reflect_getLibraryClassesWithAnnotation");
        std::vector<int64_t> ids;
        for (const auto& classDef : ProgramCatalog::classesWithAnnotation(ctx.env, library, annotation))
        {
            ids.push_back(context.getOrCreateClassHandle(classDef));
        }
        return context.mirrorArray(ctx.env, toHandleArray(ids), HandleType::CLASS);
    }

    Value ReflectionNatives::__reflect_findClassesWithAnnotation(void* userData, environment::NativeContext& ctx, std::span<const Value> args)
    {
        validateArgCount(args, 1, "__reflect_findClassesWithAnnotation");
        auto& context = ReflectionContext::of(userData, ctx);
        const std::string annotation = stringArg(args[0], "__reflect_findClassesWithAnnotation");
        std::vector<int64_t> ids;
        for (const auto& classDef : ProgramCatalog::classesWithAnnotation(ctx.env, std::nullopt, annotation))
        {
            ids.push_back(context.getOrCreateClassHandle(classDef));
        }
        return context.mirrorArray(ctx.env, toHandleArray(ids), HandleType::CLASS);
    }

    Value ReflectionNatives::__reflect_getClassLibrary(void* userData, environment::NativeContext& ctx, std::span<const Value> args)
    {
        validateArgCount(args, 1, "__reflect_getClassLibrary");
        auto& context = ReflectionContext::of(userData, ctx);
        const int64_t handle = context.resolveMirror(ctx.env, args[0], HandleType::CLASS).handle;
        if (auto classDef = context.getClass(handle))
        {
            return context.libraryMirror(ctx.env, ProgramCatalog::libraryOf(*classDef));
        }
        if (auto iface = context.getInterface(handle))
        {
            return context.libraryMirror(ctx.env, ProgramCatalog::libraryOf(*iface));
        }
        return Value(nullptr);  // an array, a primitive, a type parameter
    }

    Value ReflectionNatives::__reflect_getClassSourceFile(void* userData, environment::NativeContext& ctx, std::span<const Value> args)
    {
        validateArgCount(args, 1, "__reflect_getClassSourceFile");
        auto& context = ReflectionContext::of(userData, ctx);
        const int64_t handle = context.resolveMirror(ctx.env, args[0], HandleType::CLASS).handle;
        std::string file;
        if (auto classDef = context.getClass(handle)) file = classDef->getOrigin().sourceFile;
        else if (auto iface = context.getInterface(handle)) file = iface->getOrigin().sourceFile;
        // "" when unknown: lib/reflect cannot declare string? (primitives are
        // not nullable), so getSourceFile() returns "" there.
        return Value(file);
    }

    void ReflectionNatives::registerDiscoveryNatives(environment::registry::NativeRegistry& registry, void* context)
    {
        auto add = [&](const char* name, NativeFn fn) { registry.registerNativeFunction(name, { context, fn }); };
        add("__reflect_getLoadedLibraries", __reflect_getLoadedLibraries);
        add("__reflect_getLibraryClasses", __reflect_getLibraryClasses);
        add("__reflect_getLibraryInterfaces", __reflect_getLibraryInterfaces);
        add("__reflect_getLibraryClassesWithAnnotation", __reflect_getLibraryClassesWithAnnotation);
        add("__reflect_findClassesWithAnnotation", __reflect_findClassesWithAnnotation);
        add("__reflect_getClassLibrary", __reflect_getClassLibrary);
        add("__reflect_getClassSourceFile", __reflect_getClassSourceFile);
    }
}
