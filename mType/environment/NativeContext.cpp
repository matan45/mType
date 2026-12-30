#include "NativeContext.hpp"
#include "Environment.hpp"
#include "registry/ClassDefinition.hpp"
#include "../vm/runtime/utils/ErrorLocationHelper.hpp"

namespace environment {
    void NativeContext::throwException(const std::string& type, const std::string& message) {
        using vm::runtime::utils::ErrorLocationHelper;
        const auto named = env ? env->findClass(type) : nullptr;
        if (named && (type == "Exception" || named->isSubclassOf("Exception"))) {
            ErrorLocationHelper::throwUserException(env, type, message);
        }
        // The program has no exception of that name: the text names it.
        ErrorLocationHelper::throwUserException(env, "RuntimeException", type + ": " + message);
    }
}
