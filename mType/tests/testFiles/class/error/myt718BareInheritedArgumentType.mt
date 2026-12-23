// MYT-718: the arguments are checked against the inherited method.
class Base {
    public constructor() {}
    public function greet(string name): string { return "hi " + name; }
}

class Child extends Base {
    public constructor() : super() {}
    public function run(): string { return greet(5); }
}

print(new Child().run());
