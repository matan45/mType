// MYT-743: @ToString generates an override of a final method.
class Base {
    public constructor() {}
    public final function toString(): string { return "a"; }
}

@ToString
class Child extends Base {
    public int z;
}
