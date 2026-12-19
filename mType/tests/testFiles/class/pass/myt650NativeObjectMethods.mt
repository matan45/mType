// MYT-650: hashCode, toString and equals on a class that declares none run the
// native Object methods. The lookup that finds no bytecode for them is an index
// now instead of a scan of every function; the answers are unchanged. An
// override wins, a subclass keeps the native methods it does not override, and
// an Object-typed receiver and a call site that sees several classes dispatch
// the same way. Loops of 3000 calls let the JIT (and OSR) take the
// same paths as the interpreter.
interface Named {
    function name(): string;
}

class Plain implements Named {
    public string label;
    public constructor(string label) { this.label = label; }
    public function name(): string { return this.label; }
}

class Custom implements Named {
    public string label;
    public constructor(string label) { this.label = label; }
    public function name(): string { return this.label; }
    public function hashCode(): int { return 7; }
    public function toString(): string { return "Custom(" + this.label + ")"; }
    public function equals(Custom other): bool { return this.label == other.label; }
}

class Child extends Plain {
    public constructor(string label) : super(label) {}
    public function toString(): string { return "Child(" + this.label + ")"; }
}

Plain a = new Plain("a");
Plain c = new Plain("c");
// The native toString holds an identity hash: compare it, do not print it.
print(a.toString() == a.toString());
print(a.toString() == c.toString());
print(a.equals(a));
print(a.equals(c));
print(a.equals(null));
print(a.hashCode() == a.hashCode());

Custom k = new Custom("k");
print(k.toString());
print(k.hashCode());
print(k.equals(new Custom("k")));

Child ch = new Child("ch");
print(ch.toString());
print(ch.hashCode() == ch.hashCode());
print(ch.equals(ch));

Object o = a;
print(o.toString() == a.toString());
print(o.hashCode() == a.hashCode());

Object[] mix = new Object[3];
mix[0] = a;
mix[1] = k;
mix[2] = ch;
int stable = 0;
int customs = 0;
int selfEqual = 0;
for (int i = 0; i < 3000; i++) {
    Object item = mix[i % 3];
    if (item.hashCode() == item.hashCode()) { stable = stable + 1; }
    if (item.toString() == "Custom(k)") { customs = customs + 1; }
    if (a.equals(a)) { selfEqual = selfEqual + 1; }
}
print("stable " + stable);
print("customs " + customs);
print("selfEqual " + selfEqual);
