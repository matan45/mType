// MYT-601: a failing `(T) o` with the class-level T of Box<Num>, inside a
// method called from a JIT-compiled function. The method is no longer inlined
// (it uses T at run time), its cast now throws like the interpreter's, and
// the compiled caller stops instead of reading `g.v` from a Tag.

class Num {
    public int v;
    public constructor(int v) { this.v = v; }
}

class Tag {
    public constructor() {}
}

class Box<T> {
    public constructor() {}
    public function cast(Object o): T { return (T) o; }
}

function getV(Box<Num> b, Object o): int {
    Num g = b.cast(o);
    return g.v;
}

Box<Num> bx = new Box<Num>();
Object o = new Num(2);
int sum = 0;
int r = 0;
while (r < 300) {
    if (r == 299) { o = new Tag(); }
    sum = sum + getV(bx, o);
    r = r + 1;
}
print(sum);
