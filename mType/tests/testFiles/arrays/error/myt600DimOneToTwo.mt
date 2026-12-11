// MYT-600: array dimension counts must match on assignment. A one-dimensional array is not a `Num[][]`.

class Num {
    public int v;
    public constructor(int v) { this.v = v; }
}

Num[] flat = new Num[1];
Num[][] grid = flat;
print("unreachable");
