// MYT-609: a local declared without a type (`x = value;` in a function) has
// its initializer's static type, like `var` in Java and C#: an int widened at
// compile time when it meets a float, an object or array with its class and
// type arguments, `.length` an int, and `c ? 1 : 2.5` a float. These locals
// used to be untyped: `x > 1.5` failed with "GT requires numeric operands",
// `y == 2.0` printed false, and `f = 3` stored an int into a float local.
class Num {
    public int v;
    public constructor(int v) { this.v = v; }
}

class Tag {
    public constructor() {}
}

class Bx<T> {
    public T value;
    public constructor(T value) { this.value = value; }
}

function compareInt(): bool {
    x = 2;
    return x > 1.5;
}

function equalsFloat(): bool {
    y = 2;
    return y == 2.0;
}

function objectLocal(): int {
    n = new Num(4);
    n = new Num(5);
    return n.v;
}

function genericLocal(): int {
    b = new Bx<Num>(new Num(6));
    return b.value.v;
}

function arrayLocal(): int {
    arr = new int[3];
    arr[1] = 9;
    len = arr.length + 1;
    return arr[1] + len;
}

function floatLocal(): float {
    f = 2.5;
    f = 3;
    return f / 2;
}

function ternaryLocal(bool c): float {
    t = c ? 1 : 2.5;
    return t;
}

print(compareInt());
print(equalsFloat());
print(objectLocal());
print(genericLocal());
print(arrayLocal());
print(floatLocal());
print(ternaryLocal(true) / 2);
print(ternaryLocal(false));

// Expected output:
// true
// true
// 5
// 6
// 13
// 1.5
// 0.5
// 2.5
