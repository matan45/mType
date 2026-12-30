#include "LambdaInterfaceTable.hpp"
#include <utility>
#include "BytecodeIOHelper.hpp"
#include "BytecodeReader.hpp"

namespace vm::bytecode
{
    uint64_t LambdaInterfaceTable::add(const std::string& type)
    {
        if (type.empty())
        {
            return 0;
        }
        for (size_t i = 1; i < names.size(); ++i)
        {
            if (*names[i] == type)
            {
                return i;
            }
        }
        names.push_back(std::make_shared<const std::string>(type));
        return names.size() - 1;
    }

    void LambdaInterfaceTable::write(std::ostream& out) const
    {
        std::vector<std::string> types;
        for (size_t i = 1; i < names.size(); ++i)
        {
            types.push_back(*names[i]);
        }
        BytecodeIOHelper::writeStringVector(out, types);
    }

    void LambdaInterfaceTable::read(BytecodeReader& in)
    {
        names.assign(1, nullptr);
        for (auto& type : in.stringVector())
        {
            names.push_back(std::make_shared<const std::string>(std::move(type)));
        }
    }
}
