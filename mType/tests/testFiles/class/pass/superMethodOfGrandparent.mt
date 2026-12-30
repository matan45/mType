// super.m() where the direct parent only inherits m. It was looked for in the
// direct parent's own methods, and failed at run time.
class A {
    private string tag;
    public constructor(string tag) { this.tag = tag; }
    private function own(): string { return this.tag; }
    public function hold(int x): string { return "A" + x + this.own(); }
    public function hold(string x): string { return "As" + x; }
    public function plain(): string { return "plain"; }
}
class B extends A { public constructor(string tag) : super(tag) { } }
class C extends B {
    public constructor(string tag) : super(tag) { }
    public function hold(int x): string { return "C" + super.hold(x) + super.hold("s"); }
    public function plain(): string { return "C" + super.plain(); }
}
class D extends C {
    public constructor(string tag) : super(tag) { }
    public function hold(int x): string { return "D" + super.hold(x); }
}

class Item { }
class Bag<T> { }
class GenBase<T> {
    public function hold(Bag<T> x): string { return "Base" + (x isClassOf Bag<T>); }
}
class GenMid<T> extends GenBase<Item> { }
class GenLeaf<T> extends GenMid<T> {
    public function hold(Bag<Item> x): string { return "Leaf" + super.hold(x); }
}

print(new C("t").hold(1));
print(new D("t").hold(2));
print(new C("t").plain());
print(new GenLeaf<Bag<Item>>().hold(new Bag<Item>()));
int same = 0;
for (int i = 0; i < 2000; i++) { if (new D("t").hold(1) == "DCA1tAss") { same++; } }
print(same);
