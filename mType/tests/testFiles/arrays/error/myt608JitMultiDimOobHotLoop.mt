// MYT-608: a multi-dim array read out of bounds in an OSR-compiled loop
// raises the interpreter's FlatMultiArray error. The JIT helper used to throw
// a C++ exception through the compiled frame, which ended the process.
int[][] g = new int[3][4];
int sum = 0;
for (int r = 0; r < 3000; r = r + 1) {
    int i = r % 3;
    if (r == 2999) { i = 3; }
    sum = sum + g[i][0];
}
print(sum);
