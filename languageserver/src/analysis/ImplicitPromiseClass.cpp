#include "ImplicitPromiseClass.hpp"

#include "../../../mType/environment/registry/ClassDefinition.hpp"

namespace mtype::lsp::analysis
{
    std::shared_ptr<const runtimeTypes::klass::ClassDefinition> implicitPromiseClass()
    {
        static const std::shared_ptr<const runtimeTypes::klass::ClassDefinition> instance =
            std::make_shared<runtimeTypes::klass::ClassDefinition>(kPromiseClassName);
        return instance;
    }
}
