// MYT-751: super(5) picks the private constructor.
class Base {
    private constructor(int n) { print("private"); }
    public constructor(string n) { print("public"); }
}
class Kid extends Base { public constructor() : super(5) { } }
new Kid();
