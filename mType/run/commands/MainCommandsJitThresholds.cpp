#include "MainCommands.hpp"

#include "../../vm/runtime/RuntimeFlags.hpp"

#include <cstdint>
#include <exception>
#include <iostream>
#include <string>

namespace runMain::commands
{
    namespace
    {
        void readThreshold(const std::string& arg, const std::string& flag, uint32_t& threshold)
        {
            if (arg.rfind(flag, 0) != 0) return;
            try
            {
                const int value = std::stoi(arg.substr(flag.size()));
                if (value > 0)
                {
                    threshold = static_cast<uint32_t>(value);
                    return;
                }
            }
            catch (const std::exception&)
            {
                // Not a number: the warning below.
            }
            std::cerr << "Warning: " << flag << " needs a positive number, ignoring\n";
        }
    }

    void applyJitThresholdFlags(int argc, char* argv[])
    {
        for (int i = 1; i < argc; ++i)
        {
            const std::string arg = argv[i];
            readThreshold(arg, "--jit-threshold=", vm::runtime::RuntimeFlags::jitThreshold);
            readThreshold(arg, "--osr-threshold=", vm::runtime::RuntimeFlags::osrThreshold);
        }
    }
}
