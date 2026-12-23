#pragma once

#include <string>
#include "InProcessLibraryConsumer.hpp"

namespace tests::testFramework
{
    // Builds the exe of `consumerProject` (an .mtproj; its libraries are
    // installed in the libs/ beside it), runs it and returns what it printed,
    // stderr included. The build output is added to `cleanup`. A missing
    // launcher skips the test.
    std::string runConsumerExe(const std::string& consumerProject, RemoveOnExit& cleanup);
}
