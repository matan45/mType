// MYT-608: `.length` of a multi-dim array in JIT-compiled code reports the
// outer dimension, as in the interpreter. The JIT helper used to throw for
// any multi-dim array, which ended the process.
function rows(int[][] g): int {
    return g.length;
}

int[][] g = new int[3][4];
int sum = 0;
for (int r = 0; r < 300; r = r + 1) {
    sum = sum + rows(g);
}
print(sum);
print(g[0].length);

// Expected output:
// 900
// 4
