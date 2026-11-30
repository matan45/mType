// MYT-600: a row of `Num[][]` is a `Num[]`; storing a `Num` into it used to
// compile because the element-store check peeled every `[]`.

class Num {
    public int v;
    public constructor(int v) { this.v = v; }
}

Num[][] grid = new Num[1][1];
grid[0] = new Num(1);
print("unreachable");
