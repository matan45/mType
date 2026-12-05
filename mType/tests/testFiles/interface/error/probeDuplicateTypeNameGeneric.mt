// MYT-565 probe 10b, flipped by MYT-598: a script redefines the GENERIC
// `Comparable<T>` with an extra method `tieBreak()`. The script's interface is
// reported as a duplicate declaration. It used to be ignored silently (the
// stdlib definition from the import registered first), so `Ticket` compiled
// without implementing `tieBreak()`.

import * from "../../lib/interfaces/Comparable.mt";

interface Comparable<T> {
    function compareTo(T other): int;
    function tieBreak(): int;
}

class Ticket implements Comparable<Ticket> {
    private int n;
    public constructor(int n) { this.n = n; }
    public function getN(): int { return this.n; }
    public function compareTo(Ticket other): int { return this.n - other.getN(); }
}

Ticket a = new Ticket(3);
Ticket b = new Ticket(5);
print(a.compareTo(b));
print("local Comparable ignored");

// Expected error: Duplicate interface declaration: 'Comparable' has already
// been declared as an interface
