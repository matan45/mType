// MYT-751: two constructors that call each other.
class Base { public constructor() { print("Base()"); } }
class Kid extends Base {
    public constructor(bool b) { this(1); }
    public constructor(int n) { this(true); }
}
new Kid(true);
