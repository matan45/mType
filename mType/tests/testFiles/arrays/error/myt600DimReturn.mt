// MYT-600: array dimension counts must match on assignment. Returns too.

class Num {
    public int v;
    public constructor(int v) { this.v = v; }
}

function flatten(Num[][] grid): Num[] {
    return grid;
}

print(flatten(new Num[1][1]).length);
