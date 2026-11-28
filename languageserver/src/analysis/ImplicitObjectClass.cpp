#include "ImplicitObjectClass.hpp"

#include "../../../mType/ast/AccessModifier.hpp"
#include "../../../mType/environment/registry/ClassDefinition.hpp"
#include "../../../mType/environment/registry/MethodDefinition.hpp"
#include "../../../mType/types/UnifiedType.hpp"
#include "../../../mType/value/ParameterType.hpp"

#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

namespace mtype::lsp::analysis
{
    namespace
    {
        using ParamList = std::vector<std::pair<std::string, value::ParameterType>>;
        using UnifiedParamList = std::vector<std::pair<std::string, ::types::UnifiedTypePtr>>;

        // Unified types use `classType(<display name>)` — the same shape
        // SymbolRegistrationVisitor builds for user methods — so hover and
        // completion render `toString(): string` exactly like user code.
        void addPublicMethod(runtimeTypes::klass::ClassDefinition& cls,
                             const std::string& name,
                             value::ValueType returnType,
                             const std::string& returnDisplay,
                             const ParamList& params,
                             const UnifiedParamList& unifiedParams)
        {
            auto method = std::make_shared<runtimeTypes::klass::MethodDefinition>(
                name,
                returnType,
                params,
                nullptr,  // no body — native in the engine
                false,    // instance method
                ::types::UnifiedType::classType(returnDisplay),
                unifiedParams,
                std::vector<ast::GenericTypeParameter>{},
                std::unordered_map<std::string, std::string>{},
                ast::AccessModifier::PUBLIC);
            cls.addInstanceMethod(name, method);
        }

        std::shared_ptr<const runtimeTypes::klass::ClassDefinition> buildObjectClass()
        {
            auto cls = std::make_shared<runtimeTypes::klass::ClassDefinition>(kObjectClassName);
            const ParamList noParams;
            const UnifiedParamList noUnifiedParams;
            const ParamList equalsParams{
                {"other", value::ParameterType::forClass(kObjectClassName)}};
            const UnifiedParamList equalsUnifiedParams{
                {"other", ::types::UnifiedType::classType(kObjectClassName)}};

            addPublicMethod(*cls, "toString", value::ValueType::STRING, "string",
                            noParams, noUnifiedParams);
            addPublicMethod(*cls, "equals", value::ValueType::BOOL, "bool",
                            equalsParams, equalsUnifiedParams);
            addPublicMethod(*cls, "hashCode", value::ValueType::INT, "int",
                            noParams, noUnifiedParams);
            // The runtime returns a reflection `Class` (MYT-42); scripts write
            // `Class c = obj.getClass();`.
            addPublicMethod(*cls, "getClass", value::ValueType::OBJECT, "Class",
                            noParams, noUnifiedParams);
            return cls;
        }
    }

    std::shared_ptr<const runtimeTypes::klass::ClassDefinition> implicitObjectClass()
    {
        static const std::shared_ptr<const runtimeTypes::klass::ClassDefinition> instance =
            buildObjectClass();
        return instance;
    }
}
