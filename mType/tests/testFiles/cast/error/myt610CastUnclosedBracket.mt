// MYT-610: a cast whose type argument has an unclosed `[` is still parsed as
// a cast (the structural cast check commits on a broken type), so the type
// parser reports the bad type ("Expected token type ...") instead of the
// tokens being misread as a comparison and an index expression.
class Num {
    public int v;
    public constructor(int v) { this.v = v; }
}

class Bx<T> {
    public T value;
    public constructor(T value) { this.value = value; }
}

Object o = new Bx<Num>(new Num(1));
Bx<Num> b = (Bx<Num[>) o;
print(b.value.v);
