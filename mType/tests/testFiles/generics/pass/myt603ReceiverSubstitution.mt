// MYT-603 (1): receiver type arguments are substituted into method returns
// and field reads: through a parameterized receiver, an inherited member, an
// array type argument and a chain. Also a call on another receiver passed as
// an argument (`p.take(other.get())`), which must use `other`'s binding
// (Tag), not `p`'s (Num).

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

class Taker<T> {
    public T held;
    public constructor(T held) { this.held = held; }
    public function take(Tag t): int { return 1; }
}

Bx<Num> b = new Bx<Num>(new Num(2));
Num n = b.get();
Num m = b.value;
print(n.v + m.v);
print(b.get().v);
Sub s = new Sub(new Num(5));
Num fromSub = s.get();
print(fromSub.v);
print(s.value.v);
Num[] xs = new Num[3];
Bx<Num[]> arrays = new Bx<Num[]>(xs);
print(arrays.get().length);
Taker<Num> p = new Taker<Num>(new Num(1));
Bx<Tag> other = new Bx<Tag>(new Tag());
print(p.take(other.get()));

// Expected output:
// 4
// 2
// 5
// 5
// 3
// 1
