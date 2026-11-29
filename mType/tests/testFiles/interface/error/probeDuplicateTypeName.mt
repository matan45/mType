// MYT-565 probe 10 (tripwire): a script defines its own NON-generic
// `interface Comparable` while its import closure already defines the generic
// stdlib `Comparable<T>`. The explicit import below stands in for MYT-576's
// `Int.mt` importing `lib/interfaces/Comparable.mt`. The import registers
// first, the script's interface is silently skipped (InterfaceRegistrar.cpp),
// and the class's `implements Comparable` is then checked against the
// generic stdlib interface.
// Design element: primitives importing Comparable (MYT-576). Three registered
// fixtures have this shape and will break the same way.
// Tripwire (MYT-598): flips if cross-file duplicate interface names start being
// reported as duplicates.

import * from "../../lib/interfaces/Comparable.mt";

interface Comparable {
    function rank(): int;
}

class Ticket implements Comparable {
    public function rank(): int { return 1; }
}

print("unreachable");

// Expected error: Interface 'Comparable' expects 1 type arguments but got 0
