#pragma once
#include <cstddef>
#include <cstdint>
#include <memory>
#include <ostream>
#include <string>
#include <vector>

namespace vm::bytecode
{
    class BytecodeReader;

    /**
     * MYT-744: the interface types a program makes lambdas for, "Fn<Int, T>"
     * as the source has them. A LAMBDA instruction names one by its position;
     * position 0 is the lambda for which only an Object was asked.
     *
     * A lambda shares the name, since it can outlive the program.
     */
    class LambdaInterfaceTable
    {
    public:
        using Name = std::shared_ptr<const std::string>;

        // The position of `type`, added when it is new; 0 for an empty one.
        uint64_t add(const std::string& type);

        const Name& at(uint64_t position) const { return names[position]; }
        bool contains(uint64_t position) const { return position < names.size(); }
        size_t size() const { return names.size(); }
        // Forgets the types added after the first `count`.
        void shrinkTo(size_t count) { names.resize(count); }

        void write(std::ostream& out) const;
        void read(BytecodeReader& in);

    private:
        std::vector<Name> names{nullptr};
    };
}
