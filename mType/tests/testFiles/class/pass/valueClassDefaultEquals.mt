// MYT-570 (bug 1): a value class without its own equals compares field by
// field, like `==` on value objects (valueClassEquality.mt). The default
// Object.equals used to reject a value-object argument, so such a value was
// never equal to anything (a HashMap keyed by it stored duplicates and found
// nothing), and once compiled the JIT threw
// "Method 'Object::equals/Object' has no bytecode".

value class Pin {
    int row;
    int col;
    constructor(int row, int col) { this.row = row; this.col = col; }
}

value class OtherPin {
    int row;
    int col;
    constructor(int row, int col) { this.row = row; this.col = col; }
}

value class Name {
    string text;
    constructor(string text) { this.text = text; }
}

function countEqual(Pin a, Pin b, int times): int {
    int n = 0;
    for (int i = 0; i < times; i++) {
        if (a.equals(b)) {
            n = n + 1;
        }
    }
    return n;
}

function main(): void {
    Pin a = new Pin(1, 2);
    Pin b = new Pin(1, 2);
    Pin c = new Pin(2, 1);
    print("same fields: " + a.equals(b));
    print("different fields: " + a.equals(c));
    print("itself: " + a.equals(a));
    print("null: " + a.equals(null));
    print("== agrees: " + ((a == b) == a.equals(b)) + " " + ((a == c) == a.equals(c)));
    print("other value class, same fields: " + a.equals(new OtherPin(1, 2)));
    print("equal values hash alike: " + (a.hashCode() == b.hashCode()));
    print("short strings: " + new Name("ab").equals(new Name("ab")));
    print("long strings: " + new Name("a string longer than sixteen").equals(new Name("a string longer than sixteen")));
    print("different strings: " + new Name("ab").equals(new Name("abc")));

    // 150 calls of a 600-iteration loop: OSR- and then method-compiled.
    int total = 0;
    for (int r = 0; r < 150; r++) {
        total = total + countEqual(a, b, 600) + countEqual(a, c, 600);
    }
    print("hot equal count: " + total);
}
main();

// Expected output:
// same fields: true
// different fields: false
// itself: true
// null: false
// == agrees: true true
// other value class, same fields: false
// equal values hash alike: true
// short strings: true
// long strings: true
// different strings: false
// hot equal count: 90000
