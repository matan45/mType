// MYT-598: a script may declare an interface its import closure also declares
// when both say the same thing: the second declaration changes nothing. Many
// scripts declare their own `Comparable<T>` and also import a primitive, which
// imports the standard library's. Type parameters are compared by position
// (`E` here, `T` in the library) and parameter names are not compared.
// A declaration that differs is a duplicate: see
// interface/error/probeDuplicateTypeName*.mt.

import * from "../../lib/primitives/Int.mt";

interface Comparable<E> {
    function compareTo(E that): int;
}

class Ticket implements Comparable<Ticket> {
    private int n;
    public constructor(int n) { this.n = n; }
    public function getN(): int { return this.n; }
    public function compareTo(Ticket other): int { return this.n - other.getN(); }
}

function <T extends Comparable<T>> larger(T a, T b): T {
    if (a.compareTo(b) >= 0) { return a; }
    return b;
}

print(new Ticket(3).compareTo(new Ticket(5)));
print(larger<Ticket>(new Ticket(3), new Ticket(5)).getN());
// The library's own Comparable users still work: Int implements Comparable<Int>.
print(larger<Int>(new Int(8), new Int(2)).getValue());

// Expected output:
// -2
// 5
// 8
