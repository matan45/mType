// Box classes that are no value classes: an object of one that stays in its
// function counts as the value it holds, as it does on the heap.
class Int {
    public int value;
    public constructor(int value) { this.value = value; }
    public function getValue(): int { return this.value; }
}

class Bool {
    public bool value;
    public constructor(bool value) { this.value = value; }
    public function getValue(): bool { return this.value; }
}

class String {
    public string value;
    public constructor(string value) { this.value = value; }
    public function getValue(): string { return this.value; }
}

function condition(bool b): string {
    Bool flag = new Bool(b);
    string s = flag ? "yes" : "no";
    for (; flag;) {
        s += " loop";
        break;
    }
    if (flag) { s += " if"; }
    if (!flag) { s += " not"; }
    return s;
}

function untyped(int n): string {
    Int i = new Int(n);
    Object o = i;
    string s = "" + ((Int) o + 1) + " " + ((Int) o - 1) + " " + ((Int) o * (Int) o) + " " + (o == i) + " " + o;
    return s;
}

function texts(): string {
    String t = new String("t");
    Bool b = new Bool(false);
    string s = t + 1 + " " + (b + t) + " " + (2 + t);
    return s;
}

print(condition(true));
print(condition(false));
print(untyped(5));
print(texts());

int same = 0;
for (int i = 0; i < 1200; i++) {
    bool even = i % 2 == 0;
    string expected = even ? "yes loop if" : "no not";
    if (condition(even) == expected && untyped(5) == "6 4 25 true 5" && texts() == "t1 falset 2t") { same++; }
}
print(same);
