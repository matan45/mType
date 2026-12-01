// MYT-602 (1): the dimension count of an array argument is checked too,
// as it is for assignments since MYT-600.

class Num {
    public int v;
    public constructor(int v) { this.v = v; }
}

function takeNums(Num[] a): int {
    return a.length;
}

Num[][] grid = new Num[2][2];
print(takeNums(grid));
