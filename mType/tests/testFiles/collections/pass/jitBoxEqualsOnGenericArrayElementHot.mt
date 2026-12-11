// MYT-614 (item 6): equals() on a box held in a T[] field, called from a loop
// that OSR compiles and from a method that is compiled after 100 calls. The
// receiver's static type is T, so the call is a plain CALL_METHOD and the JIT
// takes its protocol fast path for a box receiver. That path copied the bool
// result to the primitive stack as a whole word, of which a bool defines one
// byte, so every compiled comparison was true: find() returned 300, then 200,
// then 1. One class per element type keeps each call site monomorphic, which
// the fast path requires.
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/Float.mt";
import * from "../../lib/primitives/Bool.mt";
import * from "../../lib/primitives/String.mt";

class IntBag<T> {
    T[] data;
    constructor() {
        this.data = new T[600];
    }
    public function put(int i, T v): void {
        this.data[i] = v;
    }
    public function find(T item): int {
        for (int i = 0; i < 600; i++) {
            if (this.data[i].equals(item)) {
                return i;
            }
        }
        return -1;
    }
}

class FloatBag<T> {
    T[] data;
    constructor() {
        this.data = new T[600];
    }
    public function put(int i, T v): void {
        this.data[i] = v;
    }
    public function find(T item): int {
        for (int i = 0; i < 600; i++) {
            if (this.data[i].equals(item)) {
                return i;
            }
        }
        return -1;
    }
}

class StringBag<T> {
    T[] data;
    constructor() {
        this.data = new T[600];
    }
    public function put(int i, T v): void {
        this.data[i] = v;
    }
    public function find(T item): int {
        for (int i = 0; i < 600; i++) {
            if (this.data[i].equals(item)) {
                return i;
            }
        }
        return -1;
    }
}

class BoolBag<T> {
    T[] data;
    constructor() {
        this.data = new T[600];
    }
    public function put(int i, T v): void {
        this.data[i] = v;
    }
    public function find(T item): int {
        for (int i = 0; i < 600; i++) {
            if (this.data[i].equals(item)) {
                return i;
            }
        }
        return -1;
    }
}

function main(): void {
    IntBag<Int> ints = new IntBag<Int>();
    FloatBag<Float> floats = new FloatBag<Float>();
    StringBag<String> strings = new StringBag<String>();
    BoolBag<Bool> bools = new BoolBag<Bool>();
    for (int i = 0; i < 600; i++) {
        ints.put(i, new Int(i));
        floats.put(i, new Float(i + 0.5));
        strings.put(i, new String("s" + i));
        bools.put(i, new Bool(i >= 300));
    }

    string intHits = "";
    string floatHits = "";
    string stringHits = "";
    string boolHits = "";
    int misses = 0;
    for (int r = 0; r < 120; r++) {
        int a = ints.find(new Int(300));
        int b = floats.find(new Float(300.5));
        int c = strings.find(new String("s300"));
        int d = bools.find(new Bool(true));
        if (r < 6) {
            intHits = intHits + " " + a;
            floatHits = floatHits + " " + b;
            stringHits = stringHits + " " + c;
            boolHits = boolHits + " " + d;
        }
        if (a != 300 || b != 300 || c != 300 || d != 300) {
            misses = misses + 1;
        }
    }
    print("int:" + intHits);
    print("float:" + floatHits);
    print("string:" + stringHits);
    print("bool:" + boolHits);
    print("wrong rounds of 120: " + misses);
    print("absent int: " + ints.find(new Int(9999)));
}
main();

// Expected output:
// int: 300 300 300 300 300 300
// float: 300 300 300 300 300 300
// string: 300 300 300 300 300 300
// bool: 300 300 300 300 300 300
// wrong rounds of 120: 0
// absent int: -1
