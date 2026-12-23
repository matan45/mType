import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";
class A { }
class B extends A { }
class C extends B { }

// The most specific constructor runs, whatever the declaration order.
class ByClass {
    public string ran;
    public constructor(A a) { this.ran = "A"; }
    public constructor(B b) { this.ran = "B"; }
}

class Mixed {
    public string ran;
    public constructor(Object o) { this.ran = "Object"; }
    public constructor(float f) { this.ran = "float " + f; }
    public constructor(int i) { this.ran = "int " + i; }
    public constructor(string s) { this.ran = "string " + s; }
}

class Boxed {
    public string ran;
    public constructor(string s) { this.ran = "string " + s; }
    public constructor(int i) { this.ran = "int " + (i + 1); }
}

class Pair<T> {
    public string ran;
    public constructor(T first, string label) { this.ran = "T " + label; }
    public constructor(T first, int count) { this.ran = "T " + (count + 1); }
}

class Shapes {
    public string ran;
    public constructor(A? a) { this.ran = "A?"; }
    public constructor(int[] xs) { this.ran = "int[]"; }
    public constructor(A[] items) { this.ran = "A[]"; }
    public constructor(Pair<Int> pair) { this.ran = "Pair<Int>"; }
}

value class Money {
    public final string ran;
    public constructor(A a) { this.ran = "A"; }
    public constructor(B b) { this.ran = "B"; }
}

function main(): void {
    A hidden = new B();
    print(new ByClass(new A()).ran);
    print(new ByClass(new B()).ran);
    print(new ByClass(new C()).ran);
    // The static type decides, as for a method.
    print(new ByClass(hidden).ran);

    print(new Mixed(1).ran);
    print(new Mixed(1.5).ran);
    print(new Mixed("x").ran);
    print(new Mixed(new A()).ran);

    Int five = new Int(5);
    String word = new String("w");
    print(new Boxed(five).ran);
    print(new Boxed(word).ran);
    Int? maybe = five;
    if (maybe != null) {
        print(new Boxed(maybe).ran);
    }

    print(new Pair<Int>(3, "l").ran);
    print(new Pair<Int>(new Int(3), 7).ran);
    A? none = null;
    int[] xs = [1, 2];
    A[] items = [new A(), new B()];
    print(new Shapes(none).ran);
    print(new Shapes(xs).ran);
    print(new Shapes(items).ran);
    print(new Shapes(new Pair<Int>(new Int(1), 2)).ran);

    print(new Money(new B()).ran);
    print(new Money(new A()).ran);
}

main();
