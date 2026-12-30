#include "JsonNatives.hpp"
#include <cstddef>
#include "JsonSerializer.hpp"
#include "JsonDeserializer.hpp"
#include "JsonError.hpp"
#include "JsonParser.hpp"
#include "FileWriteNative.hpp"
#include "../services/FileReader.hpp"
#include "../errors/FileException.hpp"
#include "../errors/RuntimeException.hpp"
#include "../vm/runtime/utils/ErrorLocationHelper.hpp"
#include "../value/ValueType.hpp"
#include <filesystem>

namespace json
{
    namespace
    {
        [[noreturn]] void raise(const environment::NativeContext& ctx, const std::string& message)
        {
            vm::runtime::utils::ErrorLocationHelper::throwUserException(ctx.env, "RuntimeException", message);
        }

        // Runs `work`; what is wrong with the JSON or the file becomes an
        // exception the script can catch: a RuntimeException.
        template<typename Work>
        value::Value catchable(const environment::NativeContext& ctx, Work&& work)
        {
            try
            {
                return work();
            }
            catch (const JsonError& e)
            {
                raise(ctx, e.what());
            }
            catch (const errors::FileException& e)
            {
                raise(ctx, e.getMessage());
            }
            catch (const std::filesystem::filesystem_error& e)
            {
                raise(ctx, e.what());
            }
        }
    }

    void JsonNatives::registerAll(std::shared_ptr<environment::Environment> env)
    {
        auto registry = env->getNativeRegistry();

        registry->registerNativeFunction("__json_serialize", { nullptr, __json_serialize });
        registry->registerNativeFunction("__json_serializeWithOptions", { nullptr, __json_serializeWithOptions });
        registry->registerNativeFunction("__json_deserialize", { nullptr, __json_deserialize });
        registry->registerNativeFunction("__json_deserializeAs", { nullptr, __json_deserializeAs });
        registry->registerNativeFunction("__json_format", { nullptr, __json_format });
        registry->registerNativeFunction("__json_stringify", { nullptr, __json_stringify });
        registry->registerNativeFunction("__json_readFile", { nullptr, __json_readFile });
        registry->registerNativeFunction("__json_writeFile", { nullptr, __json_writeFile });
    }

    void JsonNatives::cleanup()
    {
    }

    // ========== Serialization ==========

    value::Value JsonNatives::__json_serialize(void* userData, NativeContext& ctx, std::span<const value::Value> args)
    {
        validateArgCount(args, 1, "__json_serialize");

        SerializationOptions opts;
        opts.prettyPrint = true;
        opts.includeStaticFields = false;

        return catchable(ctx, [&] { return JsonSerializer(ctx.env, opts).serialize(args[0]); });
    }

    value::Value JsonNatives::__json_serializeWithOptions(void* userData, NativeContext& ctx, std::span<const value::Value> args)
    {
        validateArgCount(args, 3, "__json_serializeWithOptions");

        SerializationOptions opts;
        opts.includeStaticFields = extractBool(args[1], "__json_serializeWithOptions");
        opts.prettyPrint = extractBool(args[2], "__json_serializeWithOptions");

        return catchable(ctx, [&] { return JsonSerializer(ctx.env, opts).serialize(args[0]); });
    }

    // ========== Deserialization ==========

    value::Value JsonNatives::__json_deserialize(void* userData, NativeContext& ctx, std::span<const value::Value> args)
    {
        validateArgCount(args, 1, "__json_deserialize");
        const std::string jsonStr = extractString(args[0], "__json_deserialize");

        return catchable(ctx, [&] { return JsonDeserializer(ctx.env, ctx.vm.get()).deserialize(jsonStr); });
    }

    value::Value JsonNatives::__json_deserializeAs(void* userData, NativeContext& ctx, std::span<const value::Value> args)
    {
        validateArgCount(args, 2, "__json_deserializeAs");
        const std::string jsonStr = extractString(args[0], "__json_deserializeAs");
        const std::string className = extractString(args[1], "__json_deserializeAs");

        return catchable(ctx, [&] { return JsonDeserializer(ctx.env, ctx.vm.get()).deserializeAs(jsonStr, className); });
    }

    // ========== JSON String Operations ==========

    value::Value JsonNatives::__json_format(void* userData, NativeContext& ctx, std::span<const value::Value> args)
    {
        validateArgCount(args, 1, "__json_format");
        const std::string jsonStr = extractString(args[0], "__json_format");

        return catchable(ctx, [&] { return JsonParser::parse(jsonStr)->toJsonString(true); });
    }

    value::Value JsonNatives::__json_stringify(void* userData, NativeContext& ctx, std::span<const value::Value> args)
    {
        validateArgCount(args, 2, "__json_stringify");
        bool pretty = extractBool(args[1], "__json_stringify");

        SerializationOptions opts;
        opts.prettyPrint = pretty;
        opts.includeStaticFields = false;

        return catchable(ctx, [&] { return JsonSerializer(ctx.env, opts).serialize(args[0]); });
    }

    // ========== File I/O ==========

    value::Value JsonNatives::__json_readFile(void* userData, NativeContext& ctx, std::span<const value::Value> args)
    {
        validateArgCount(args, 1, "__json_readFile");
        const std::string filePath = extractString(args[0], "__json_readFile");

        return catchable(ctx, [&] { return lexer::FileReader().readFile(filePath); });
    }

    value::Value JsonNatives::__json_writeFile(void* userData, NativeContext& ctx, std::span<const value::Value> args)
    {
        validateArgCount(args, 2, "__json_writeFile");
        const std::string filePath = extractString(args[0], "__json_writeFile");
        const std::string content = extractString(args[1], "__json_writeFile");

        return catchable(ctx, [&]
        {
            FileWriteNative::writeFile(filePath, content);
            return value::Value(std::monostate{});
        });
    }

    // ========== Helpers ==========

    void JsonNatives::validateArgCount(std::span<const value::Value> args,
                                       size_t expected, const std::string& funcName)
    {
        if (args.size() != expected)
        {
            throw errors::RuntimeException(
                funcName + " expects " + std::to_string(expected) +
                " argument(s), got " + std::to_string(args.size()));
        }
    }

    std::string JsonNatives::extractString(const value::Value& arg,
                                           const std::string& funcName)
    {
        // MYT-317: SSO-aware. Folds all three string forms into one branch.
        if (value::isAnyString(arg))
            return std::string(value::asStringView(arg));

        throw errors::RuntimeException(funcName + ": expected string argument");
    }

    bool JsonNatives::extractBool(const value::Value& arg,
                                   const std::string& funcName)
    {
        if (value::isBool(arg))
            return value::asBool(arg);

        throw errors::RuntimeException(funcName + ": expected bool argument");
    }
}


