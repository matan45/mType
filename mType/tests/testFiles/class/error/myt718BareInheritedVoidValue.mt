// MYT-718: a bare call of an inherited void method has no value.
class Base {
    public constructor() {}
    public function log(): void {}
}

class Child extends Base {
    public constructor() : super() {}
    public function run(): void { print(log()); }
}

new Child().run();
