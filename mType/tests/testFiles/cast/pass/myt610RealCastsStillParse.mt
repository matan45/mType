// MYT-610: parenthesized types still cast: type arguments (including a
// nested `>>`), array types and primitive keywords. A type with arguments or
// `[]` is a cast whatever follows the `)`, e.g. `(Num[])(ao)`.
class Num {
    public int v;
    public constructor(int v) { this.v = v; }
}

class Bx<T> {
    public T value;
    public constructor(T value) { this.value = value; }
}

Object o = new Bx<Num>(new Num(6));
print(((Bx<Num>) o).value.v);
Object on = new Bx<Bx<Num>>(new Bx<Num>(new Num(8)));
print(((Bx<Bx<Num>>) on).value.value.v);
Num[] na = [new Num(1), new Num(2)];
Object ao = na;
print(((Num[]) ao).length);
print(((Num[])(ao)).length);
float f = 2.7;
print((int) -f);

// Expected output:
// 6
// 8
// 2
// 2
// -2
