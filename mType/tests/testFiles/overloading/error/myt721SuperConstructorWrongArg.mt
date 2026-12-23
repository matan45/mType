class Base {
    public int n;
    public constructor(int n) { this.n = n; }
}
class Sub extends Base {
    public constructor() : super("x") { }
}
new Sub();
