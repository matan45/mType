// MYT-600: array dimension counts must match on assignment.
// `Num[] flat = grid` with a `Num[][]` grid used to compile: element types
// were compared after peeling every `[]`.

class Num {
    public int v;
    public constructor(int v) { this.v = v; }
}

Num[][] grid = new Num[2][2];
Num[] flat = grid;
print("unreachable");
