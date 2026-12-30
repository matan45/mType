// The constructor that this(...) calls runs the parent's, so this one may not.
class Base {
    public constructor(int n) { print("base " + n); }
}

class Kid extends Base {
    public constructor() : super(1) { this(2); }
    public constructor(int n) : super(n) { print("kid " + n); }
}

new Kid();
