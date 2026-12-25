// MYT-751: it called itself until the stack was full.
class Base { public constructor() { print("Base()"); } }
class Kid extends Base {
    public constructor(bool b) { this(b); }
    public constructor(int n) { print("n" + n); }
}
new Kid(true);
