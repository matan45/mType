// MYT-600: a generic function with an `int[]` parameter used to fail to
// register ("Cannot get generic name from concrete type"): scanning its
// parameters for type-parameter uses asked the `int` element for a name.

class Num {
    public int v;
    public constructor(int v) { this.v = v; }
}

function <T> first(T x, int[] counts): T {
    return x;
}

int[] counts = new int[1];
Num n = first(new Num(4), counts);
print(n.v);

// Expected output:
// 4
