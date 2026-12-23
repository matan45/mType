import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";
class A { }
class B extends A { }

class Base {
    public string ran;
    public constructor(A a) { this.ran = "A"; }
    public constructor(B b) { this.ran = "B"; }
    public constructor(int i) { this.ran = "int " + (i + 1); }
    public constructor(string s) { this.ran = "string " + s; }

    public function show(A a): string { return "show A"; }
    public function show(B b): string { return "show B"; }
    public function show(int i): string { return "show int " + (i + 1); }
    public function show(string s): string { return "show string " + s; }
}

class FromB extends Base {
    public constructor(B b) : super(b) { }
    public constructor(Int i) : super(i) { }
    public constructor(string s, int times) { this(new B()); this.ran = this.ran + s + times; }

    public function show(A a): string { return "over " + super.show(a); }
    public function all(): void {
        print(super.show(new A()));
        print(super.show(new B()));
        print(super.show(4));
        print(super.show("s"));
        print(super.show(new Int(8)));
        print(show(new B()));
        print(show(new A()));
        print(show("bare"));
        print(show(1));
    }

    public function show(B b): string { return "own B"; }
    public function show(string s): string { return "own string " + s; }
    public function show(int i): string { return "own int " + i; }
}

class Crate<T> {
    protected T item;
    public string ran;
    public constructor(T item, int n) { this.item = item; this.ran = "int " + n; }
    public constructor(T item, string s) { this.item = item; this.ran = "string " + s; }
    public function put(T item): T { this.item = item; return item; }
}

class IntCrate extends Crate<Int> {
    public constructor() : super(1, "one") { }
    public function put(Int item): Int { return super.put(item); }
    public function bump(): Int { return super.put(41); }
}

function main(): void {
    print(new FromB(new B()).ran);
    print(new FromB(new Int(1)).ran);
    print(new FromB("-", 2).ran);
    new FromB(new B()).all();
    IntCrate crate = new IntCrate();
    print(crate.ran);
    print(crate.bump().getValue() + 1);
}

main();
