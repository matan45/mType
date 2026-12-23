// MYT-718: a private method of the parent is not inherited.
class Base {
    public constructor() {}
    private function secret(): int { return 1; }
}

class Child extends Base {
    public constructor() : super() {}
    public function run(): int { return secret(); }
}

print(new Child().run());
