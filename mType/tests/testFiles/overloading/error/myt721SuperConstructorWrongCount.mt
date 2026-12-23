class Base {
    public constructor(int n) { }
}
class Sub extends Base {
    public constructor() : super(1, 2) { }
}
new Sub();
