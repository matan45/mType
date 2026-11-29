// MYT-565 probe 10b (LIMIT, tripwire): a script redefines the GENERIC
// `Comparable<T>` with an extra method `tieBreak()`. The stdlib definition from
// the import registers first and the script's definition is silently ignored,
// so `Ticket` compiles without implementing `tieBreak()`.
// Design element: the 37 fixtures that define their own Comparable once
// primitives import the stdlib one (MYT-576).
// Tripwire (MYT-598): flips when cross-file duplicate interface names are reported (or
// when the script's own definition wins).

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

// Expected output:
// -2
// local Comparable ignored
