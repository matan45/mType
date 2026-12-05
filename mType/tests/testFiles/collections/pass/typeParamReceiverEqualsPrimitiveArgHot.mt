// MYT-614 (item 6): equals() on a receiver typed by a type parameter, with a
// primitive argument. The compiler cannot box the literal (the parameter type
// of T.equals is unknown), so in compiled code the argument is on the
// primitive stack only. The JIT's protocol fast path for a box receiver read
// its argument from the boxed stack whatever the argument's slot type; such a
// call now takes the generic path, which boxes it.
import * from "../../lib/primitives/Int.mt";

class Holder<T> {
    T item;
    constructor(T item) {
        this.item = item;
    }
    public function countThree(int n): int {
        int c = 0;
        for (int i = 0; i < n; i++) {
            if (this.item.equals(3)) {
                c = c + 1;
            }
        }
        return c;
    }
}

function main(): void {
    Holder<Int> three = new Holder<Int>(new Int(3));
    Holder<Int> four = new Holder<Int>(new Int(4));
    int a = 0;
    int b = 0;
    for (int r = 0; r < 150; r++) {
        a = a + three.countThree(700);
        b = b + four.countThree(700);
    }
    print("three=" + a);
    print("four=" + b);
}
main();

// Expected output:
// three=105000
// four=0
