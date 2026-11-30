// MYT-600: a nested array literal gains one dimension per level. Literal
// inference used to type `[[1, 2], [3, 4]]` as `int[]`, which only passed
// because dimension counts were not compared.

class Num {
    public int v;
    public constructor(int v) { this.v = v; }
}

int[][] lit = [[1, 2], [3, 4]];
print(lit[1][0]);
int[][][] cube = [[[5]]];
print(cube[0][0][0]);
Num[][] objs = [[new Num(6)]];
print(objs[0][0].v);

// Expected output:
// 3
// 5
// 6
