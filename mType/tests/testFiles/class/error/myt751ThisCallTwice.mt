// MYT-751: the second call is not the first statement.
class Base { public constructor() { print("Base()"); } }
class Kid extends Base {
    public constructor(bool b) { this(5); this(6); }
    public constructor(int n) { print("n" + n); }
}
new Kid(true);
