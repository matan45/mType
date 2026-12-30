#pragma once

#include <string>

namespace tests::testFramework
{
    /**
     * MYT-757: a copy of a folder of mType/tests/testFiles in the temporary
     * folder of the test process, for the projects that a test builds or puts
     * libraries into. A run that is stopped leaves nothing in the source tree,
     * and two runs at once do not share a build folder.
     */
    class TempTestFiles
    {
    public:
        // `folder` is relative to testFiles ("library/projects"). Returns the
        // copy with a '/' at the end. Copied by the first call, together with
        // testFiles/lib, which the search paths of the projects name.
        static std::string copyOf(const std::string& folder);
    };
}
