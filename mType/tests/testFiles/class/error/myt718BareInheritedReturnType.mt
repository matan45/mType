// MYT-718: a bare inherited call has the type the method declares.
class Base {
    public constructor() {}
    public function name(): string { return "n"; }
}

class Child extends Base {
    public constructor() : super() {}
    public function run(): int { int n = name(); return n; }
}

print(new Child().run());
