// MYT-565 probe 5: a `value class` implements a GENERIC interface in the
// `Comparable<Self>` shape, is passed where `T extends Comparable<T>` is
// required, and is used through a `Comparable<Money>`-typed variable.
// Design element: natural ordering, `value class Int implements
// Comparable<Int>` (MYT-576).
// Note: the bound is accepted but not enforced (see probeBoundNotEnforced.mt).

import * from "../../lib/interfaces/Comparable.mt";

value class Money implements Comparable<Money> {
    private int cents;
    public constructor(int cents) { this.cents = cents; }
    public function getCents(): int { return this.cents; }
    public function compareTo(Money other): int { return this.cents - other.getCents(); }
}

function <T extends Comparable<T>> maxOf(T a, T b): T {
    if (a.compareTo(b) >= 0) {
        return a;
    }
    return b;
}

Money small = new Money(150);
Money big = new Money(990);
Money m = maxOf<Money>(small, big);
print(m.getCents());
Comparable<Money> cm = small;
print(cm.compareTo(big));

// Expected output:
// 990
// -840
