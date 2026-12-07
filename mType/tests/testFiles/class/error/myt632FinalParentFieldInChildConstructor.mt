// MYT-632: a final field is assigned only by a constructor of its class,
// through `this`. A subclass constructor does not
// assign its parent's final fields.
class Base {
    public final int c;
    constructor() { this.c = 1; }
}
class Child extends Base {
    constructor() : super() { this.c = 2; }
}
Child child = new Child();
