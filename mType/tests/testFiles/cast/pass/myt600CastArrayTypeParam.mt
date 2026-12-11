// MYT-600: `(T) o` with T bound to an array type casts like `(Num[]) o`. It
// used to go through the object cast, which threw for every array value.

class Num {
    public int v;
    public constructor(int v) { this.v = v; }
}

class Cast {
    public static function <T> asT(Object o): T {
        return (T) o;
    }
}

Num[] a = new Num[1];
a[0] = new Num(4);
Object o = a;
Num[] back = Cast::asT<Num[]>(o);
print(back[0].v);
int total = 0;
for (int r = 0; r < 3000; r = r + 1) {
    Num[] again = Cast::asT<Num[]>(o);
    total = total + again[0].v;
}
print(total);

// Expected output:
// 4
// 12000
