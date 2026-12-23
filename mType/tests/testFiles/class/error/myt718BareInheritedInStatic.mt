// MYT-718: a static method has no `this`, so no inherited instance method.
class Base {
    public constructor() {}
    public function step(): int { return 1; }
}

class Child extends Base {
    public constructor() : super() {}
    public static function run(): int { return step(); }
}

print(Child::run());
