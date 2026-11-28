import * from "../../lib/primitives/String.mt";

// MYT-533: a receiver typed by an UNBOUNDED type parameter reaches Object's
// methods. The compiler skips the method-existence check on a `T` receiver
// and dispatches by name at runtime; Object's equals/hashCode/toString exist
// on every instance, so the language server completes them on `v.`.
class Plain { }

class Box<T> {
    T v;

    public constructor(T x) {
        v = x;
    }

    public function check(): void {
        print("equals self: " + v.equals(v));
        int h = v.hashCode();
        print("hashCode is stable: " + (h == v.hashCode()));
        String s = v.toString();
        print("toString called");
    }
}

function main(): void {
    Box<Plain> box = new Box<Plain>(new Plain());
    box.check();
}

main();

// Expected output:
// equals self: true
// hashCode is stable: true
// toString called
