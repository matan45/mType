// `super.field` has the type its field is declared with, like `this.field`.

import { Int } from "../../lib/primitives/Int.mt";

class Part {
    public int length = 40;
    public string name;
    public constructor(string name) { this.name = name; }
    public function label(): string { return "part " + name; }
}

class Base {
    protected int count = 7;
    protected float ratio = 0.5;
    protected bool flag = true;
    protected string text = "base";
    protected int[] row = [1, 2, 3];
    protected Part part = new Part("p");
    protected Int box = new Int(4);
    protected Int? maybe = new Int(9);
}

class Middle extends Base {
}

function kind(int x): string { return "int"; }
function kind(float x): string { return "float"; }
function kind(bool x): string { return "bool"; }
function kind(string x): string { return "string"; }
function kind(Part x): string { return "Part"; }
function second(int[] x): int { return x[1]; }

class Derived extends Middle {
    protected string text = "derived";

    public function overloads(): void {
        print(kind(super.count) + " " + kind(super.ratio) + " " + kind(super.flag) + " " + kind(super.text) +
              " " + kind(super.part));
        print(second(super.row));
    }

    public function conversions(): void {
        float widened = super.count;
        print(widened / 2);
        print(super.count / 2);
        print(super.count + super.ratio);
        print(super.flag ? "yes" : "no");
        print(super.text + " " + text);
    }

    public function members(): void {
        print(super.row.length);
        print(super.row[1]);
        for (int x : super.row) { super.count += x; }
        print(super.count);
        print(super.part.length + " " + super.part.label());
        super.part.length += 2;
        print(super.part.length);
    }

    public function boxes(): void {
        Int sum = super.box + super.box;
        print(sum.getValue());
        int unboxed = super.box + 1;
        print(unboxed);
        print(super.box == 4);
    }

    public function stores(): void {
        super.ratio = 3;
        print(super.ratio);
        super.count = 5;
        super.count *= 3;
        super.count -= 1;
        super.text += "!";
        super.box += 6;
        print(super.count + " " + super.text + " " + super.box.getValue());
        float stored = (super.count = 8);
        int read = super.count += 2;
        print(stored + " " + read);
    }

    public function nulls(): int {
        int total = 0;
        if (super.maybe != null) {
            Int sure = super.maybe;
            total += sure.getValue() + super.maybe.getValue() + this.maybe.getValue() + maybe.getValue();
        }
        super.maybe = null;
        if (this.maybe == null) { total += 100; }
        this.maybe = new Int(1);
        if (maybe != null) { total += super.maybe.getValue(); }
        return total;
    }
}

Derived d = new Derived();
d.overloads();
d.conversions();
d.members();
d.boxes();
d.stores();
print(d.nulls());

// The parent's type arguments.
class Crate<T> {
    protected T item;
    protected T[] items;
    protected T? spare = null;
    public constructor(T item, T[] items) { this.item = item; this.items = items; }
}
class PartCrate extends Crate<Part> {
    public constructor() : super(new Part("crate"), [new Part("a"), new Part("b")]) { }
    public function show(): string {
        Part first = super.item;
        super.spare = super.items[1];
        string rest = super.spare == null ? "none" : super.spare.label();
        return first.label() + ", " + super.items.length + ", " + rest;
    }
}
print(new PartCrate().show());

class Passed<T> extends Crate<T> {
    public constructor(T item, T[] items) : super(item, items) { }
    public function get(): T { return super.item; }
}
print(new Passed<Part>(new Part("passed"), []).get().label());

// A field of the same name in the class is another field.
class Holder {
    protected Part? part = new Part("holder");
    public function name(): string { return part == null ? "null" : part.label(); }
}
class Redeclared extends Holder {
    protected Part? part = null;
    public function both(): string {
        string own = this.part == null ? "null" : this.part.label();
        string inherited = super.part == null ? "null" : super.part.label();
        super.part = null;
        return own + ", " + inherited + ", " + name();
    }
}
print(new Redeclared().both());

class Counter extends Base {
    public function run(int times): float {
        for (int i = 0; i < times; i++) {
            super.count += i % 3;
            super.ratio = super.count;
            if (super.flag && super.count > 1000) { super.count = 0; }
        }
        return super.ratio + super.count / 2;
    }
}
print(new Counter().run(20000));
