// MYT-600: the element type of `Num[][]` is `Num[]`, so a literal of `Num`
// elements does not initialize it (the literal retype used to peel every `[]`).

class Num {
    public int v;
    public constructor(int v) { this.v = v; }
}

Num[][] grid = [new Num(1)];
print("unreachable");
