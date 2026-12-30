class Num { public constructor() {} }
class Other { public constructor() {} }
class Holder<T> {
    private T value;
    public constructor(T value) { this.value = value; }
    public function get(): T { return this.value; }
}
class NumHolder extends Holder<Num> {
    public constructor() : super(new Num()) { }
    public function f(): Other { Other o = super.get(); return o; }
}
new NumHolder().f();
