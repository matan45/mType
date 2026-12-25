// MYT-751: neither branch is the first statement of the constructor.
class Base { public constructor() { print("Base()"); } }
class Kid extends Base {
    public constructor(bool b) { if (b) { this(5); } else { this(6); } }
    public constructor(int n) { print("n" + n); }
}
new Kid(true);
