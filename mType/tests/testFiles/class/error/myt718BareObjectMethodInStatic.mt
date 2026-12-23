// MYT-718: a static method has no `this` to turn into text.
class Child {
    public constructor() {}
    public static function run(): string { return toString(); }
}

print(Child::run());
