// MYT-614 (item 4): the native hashCode(x) on a box that arrives boxed. The
// compiler unboxes a statically typed Int/Float/Bool argument, but a box
// reached through a type parameter, and every boxed String, reaches the
// native as a value object; it used to hash those to 0. A box must hash as
// the primitive it wraps, which is also what its own hashCode() returns.
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/Float.mt";
import * from "../../lib/primitives/Bool.mt";
import * from "../../lib/primitives/String.mt";

class Holder<T> {
    private T item;
    public constructor(T item) {
        this.item = item;
    }
    public function hashOfItem(): int {
        return hashCode(this.item);
    }
}

function main(): void {
    Holder<Int> hi = new Holder<Int>(new Int(7));
    print("Int through T: " + (hi.hashOfItem() == hashCode(7)));

    Holder<Float> hf = new Holder<Float>(new Float(2.5));
    print("Float through T: " + (hf.hashOfItem() == hashCode(2.5)));

    Holder<Bool> hb = new Holder<Bool>(new Bool(true));
    print("Bool through T: " + (hb.hashOfItem() == hashCode(true)));

    Holder<String> hs = new Holder<String>(new String("abc"));
    print("String through T: " + (hs.hashOfItem() == hashCode("abc")));

    String boxed = new String("abc");
    print("statically typed String: " + (hashCode(boxed) == hashCode("abc")));

    Int seven = new Int(7);
    print("same as the box's own hashCode(): " + (hi.hashOfItem() == seven.hashCode()));

    Holder<Int> other = new Holder<Int>(new Int(8));
    print("different values differ: " + (hi.hashOfItem() != other.hashOfItem()));
}
main();

// Expected output:
// Int through T: true
// Float through T: true
// Bool through T: true
// String through T: true
// statically typed String: true
// same as the box's own hashCode(): true
// different values differ: true
