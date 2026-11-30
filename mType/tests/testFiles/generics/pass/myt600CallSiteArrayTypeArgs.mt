// MYT-600: array types as explicit type arguments of a function call
// (`id<Num[]>(a)`). The call-site parser accepted only names and nested
// `<...>`, so `id<Num[]>(a)` was parsed as comparisons. A `[]` after a nested
// `>>` belongs to the outer type: `Bx<Bx<Num>>[]`.

class Num {
    public int v;
    public constructor(int v) { this.v = v; }
}

class Bx<T> {
    private T v;
    public constructor(T v) { this.v = v; }
    public function get(): T { return this.v; }
    public function put(T v): void { this.v = v; }
}

function <T> id(T x): T {
    return x;
}

Num[] a = new Num[1];
a[0] = new Num(3);
Num[] r1 = id<Num[]>(a);
print(r1[0].v);

Num[][] g = new Num[1][1];
g[0][0] = new Num(6);
Num[][] r2 = id<Num[][]>(g);
print(r2[0][0].v);

int[] xs = new int[2];
int[] r3 = id<int[]>(xs);
print(r3.length);

Bx<Num[]> b = new Bx<Num[]>(a);
Bx<Num[]> r4 = id<Bx<Num[]>>(b);
print(r4.get().length);

Bx<Bx<Num>>[] bs = new Bx<Bx<Num>>[1];
bs[0] = new Bx<Bx<Num>>(new Bx<Num>(new Num(8)));
Bx<Bx<Num>>[] r5 = id<Bx<Bx<Num>>[]>(bs);
print(r5[0].get().get().v);

// Expected output:
// 3
// 6
// 2
// 1
// 8
