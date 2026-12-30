// MYT-498: a bare write to a field inherited from a generic parent is
// type-checked against the field's type seen through the extends clause
// (Num). It used to declare a local and skip the check.
class Num { }
class Tag { }

class Base<T> {
    protected T value;
    public constructor() { }
}

class Kid extends Base<Num> {
    public constructor(): super() {}
    public function set(): void { value = new Tag(); }
}

new Kid().set();
