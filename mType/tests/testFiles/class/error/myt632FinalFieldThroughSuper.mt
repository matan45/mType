// MYT-632: a final field is assigned only by a constructor of its class,
// through `this`. `super.c = v` in a subclass method is a
// store outside the declaring class's constructors.
class Base {
    public final int c;
    constructor() { this.c = 1; }
}
class Child extends Base {
    constructor() : super() { }
    public function reset(): void { super.c = 0; }
}
new Child().reset();
