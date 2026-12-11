// MYT-570: equals / hashCode / toString on a class that declares none of them
// run the native Object methods in both tiers. The interpreter always did;
// once the calling code was compiled, the JIT threw
// "Method 'Object::equals/Object' has no bytecode" instead.
// Reading has a float field, so no equals/hashCode is synthesized for it.
import * from "../../lib/reflect/Class.mt";

class Reading {
    float v;
    constructor(float v) { this.v = v; }
}

// Per call: 600 * (1 + 10 + 100 + 1000) = 666600.
function hot(Reading a, Reading b, Reading c): int {
    int n = 0;
    for (int i = 0; i < 600; i++) {
        if (a.equals(b)) {
            n = n + 1;
        }
        if (!a.equals(c)) {
            n = n + 10;
        }
        if (a.hashCode() == b.hashCode()) {
            n = n + 100;
        }
        if (a.toString() == b.toString()) {
            n = n + 1000;
        }
    }
    return n;
}

function main(): void {
    Reading a = new Reading(1.5);
    Reading b = new Reading(1.5);
    Reading c = new Reading(2.5);
    print("cold equals: " + a.equals(b));
    print("cold different: " + a.equals(c));
    print("getClass: " + a.getClass().getName());
    int total = 0;
    for (int r = 0; r < 150; r++) {
        total = total + hot(a, b, c);
    }
    print("hot total: " + total);
}
main();

// Expected output:
// cold equals: true
// cold different: false
// getClass: Reading
// hot total: 99990000
