// MYT-565 probe 10, flipped by MYT-598: a script defines its own NON-generic
// `interface Comparable` while its import closure already defines the generic
// stdlib `Comparable<T>`. The explicit import below stands in for
// `Int.mt` importing `lib/interfaces/Comparable.mt` (MYT-576). The script's
// interface is reported as a duplicate declaration, like a duplicate class.
// It used to be skipped silently (the import registered first), and the
// class's `implements Comparable` was then checked against the generic stdlib
// interface: "Interface 'Comparable' expects 1 type arguments but got 0".

import * from "../../lib/interfaces/Comparable.mt";

interface Comparable {
    function rank(): int;
}

class Ticket implements Comparable {
    public function rank(): int { return 1; }
}

print("unreachable");

// Expected error: Duplicate interface declaration: 'Comparable' has already
// been declared as an interface
