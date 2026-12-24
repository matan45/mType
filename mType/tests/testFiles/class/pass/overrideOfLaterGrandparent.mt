// MYT-742: the method X overrides is in a grandparent declared after it. This was
// "marked with @Override but does not override".
class X extends M {
    @Override
    public function g(): int { return 1; }
}
class M extends T { }
class T { public function g(): int { return 2; } }

T x = new X();
print(x.g());
