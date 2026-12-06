// MYT-627: an inherited field named `length` is read through a subclass
// receiver and a base receiver, and a `length` field of another type keeps its
// type (it was typed int by name, like an array length).
class Base {
    public int length;
    public constructor(int n) { this.length = n; }
}
class Child extends Base {
    public constructor(int n) : super(n) { }
    public function doubled(): int { return this.length * 2; }
}
class Label {
    public string length;
    public constructor(string s) { this.length = s; }
}

Child c = new Child(5);
print(c.length);
print(c.doubled());
Base b = c;
print(b.length);

Label l = new Label("long");
string text = l.length + "!";
print(text);

// Expected output:
// 5
// 10
// 5
// long!
