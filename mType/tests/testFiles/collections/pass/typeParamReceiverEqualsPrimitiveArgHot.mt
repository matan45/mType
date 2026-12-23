// MYT-614 (item 6): equals() on a receiver typed by a type parameter, hot.
// MYT-734: the argument is a box; a primitive one is a compile error
// (typeChecking/error/myt734EqualsTypeParameter), because T's equals takes an
// Object.
import * from "../../lib/primitives/Int.mt";

class Holder<T> {
    T item;
    constructor(T item) {
        this.item = item;
    }
    public function countThree(int n): int {
        int c = 0;
        for (int i = 0; i < n; i++) {
            if (this.item.equals(new Int(3))) {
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
