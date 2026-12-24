// MYT-742: @Override is checked once all parents are known, wherever they are declared.
class X extends M {
    @Override
    public function nope(): int { return 1; }
}
class M extends T { }
class T { public function g(): int { return 2; } }

print(new X().nope());
