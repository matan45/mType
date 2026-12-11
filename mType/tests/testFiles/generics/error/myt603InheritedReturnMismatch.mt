// MYT-603 (1): a method inherited from a parameterized parent
// (Sub extends Bx<Num>) returns the parent's T seen through the subclass.

class Num {
    public int v;
    public constructor(int v) { this.v = v; }
}

class Tag {
    public constructor() {}
}

class Bx<T> {
    public T value;
    public constructor(T value) { this.value = value; }
    public function get(): T { return this.value; }
}

class Sub extends Bx<Num> {
    public constructor(Num n) : super(n) {}
}

Sub s = new Sub(new Num(1));
Tag t = s.get();
