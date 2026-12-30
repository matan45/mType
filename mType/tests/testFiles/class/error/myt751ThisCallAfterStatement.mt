// MYT-751: Base() and the field initializers ran twice, and the final field was stored twice.
class Base { public constructor() { print("Base()"); } }
class Kid extends Base {
    public final int f = 7;
    public constructor() { print("first"); this(5); }
    public constructor(int n) { print("n"); }
}
new Kid();
