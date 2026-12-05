// MYT-623 control: the relaxed check covers only a class calling a method it
// declares (or inherits) itself. A sibling subclass still cannot call another
// subclass's protected override through a base-typed receiver.

class Base {
    protected function secret(): int { return 1; }
}

class Left extends Base {
    protected function secret(): int { return 2; }
}

class Right extends Base {
    public function peek(Base other): int { return other.secret(); }
}

print(new Right().peek(new Left()));
