#include "ImplicitArrayClass.hpp"

#include "../../../mType/ast/AccessModifier.hpp"
#include "../../../mType/environment/registry/ClassDefinition.hpp"
#include "../../../mType/environment/registry/FieldDefinition.hpp"
#include "../../../mType/types/UnifiedType.hpp"
#include "../../../mType/value/ValueType.hpp"

namespace mtype::lsp::analysis
{
    namespace
    {
        std::shared_ptr<const runtimeTypes::klass::ClassDefinition> buildArrayClass()
        {
            auto cls = std::make_shared<runtimeTypes::klass::ClassDefinition>(kArrayClassName);
            // `classType("int")` — the shape SymbolRegistrationVisitor gives
            // user fields, so completion/hover render `length: int`.
            auto length = std::make_shared<runtimeTypes::klass::FieldDefinition>(
                "length",
                value::ValueType::INT,
                ::types::UnifiedType::classType("int"),
                value::Value{},
                false,  // instance
                true,   // final: arrays are fixed-size
                ast::AccessModifier::PUBLIC);
            cls->addInstanceField("length", length);
            return cls;
        }
    }

    std::shared_ptr<const runtimeTypes::klass::ClassDefinition> implicitArrayClass()
    {
        static const std::shared_ptr<const runtimeTypes::klass::ClassDefinition> instance =
            buildArrayClass();
        return instance;
    }
}
