#pragma once
#include <vector>
#include "Diagnostic.hpp"

namespace diagnostics
{
    // Adds to `all` what it does not hold yet. A build compiles an imported file
    // once for each file that imports it, and finds the same warnings each time.
    void addNew(std::vector<Diagnostic>& all, std::vector<Diagnostic> more);
}
