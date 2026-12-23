// MYT-718: the result of a bare call of the class's own method has the type the
// method declares; an int used to hold this string.
class A {
    public constructor() {}
    public function m(): string { return "s"; }
    public function f(): int { int n = m(); return n; }
}

print(new A().f());
