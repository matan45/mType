// MYT-754: arrays with more dimensions than a compiled call had room for.
function dimensions17(int n): int {
    int t = 0;
    for (int i = 0; i < 2000; i++) {
        int[][][][][][][][][][][][][][][][][] a = new int[1][1][1][1][1][1][1][1][1][1][1][1][1][1][1][1][n];
        t += a[0][0][0][0][0][0][0][0][0][0][0][0][0][0][0][0].length;
    }
    return t;
}
function dimensions24(int n): int {
    int t = 0;
    for (int i = 0; i < 2000; i++) {
        int[][][][][][][][][][][][][][][][][][][][][][][][] a = new int[1][1][1][1][1][1][1][1][1][1][1][1][1][1][1][1][1][1][1][1][1][1][1][n];
        t += a[0][0][0][0][0][0][0][0][0][0][0][0][0][0][0][0][0][0][0][0][0][0][0].length;
    }
    return t;
}
print(dimensions17(3));
print(dimensions24(2));
