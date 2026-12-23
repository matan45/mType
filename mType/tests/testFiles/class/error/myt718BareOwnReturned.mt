// MYT-718: the type of a bare own call is checked where the result is returned.
class A {
    public constructor() {}
    public function m(): string { return "s"; }
    public function f(): int { return m(); }
}

print(new A().f());
