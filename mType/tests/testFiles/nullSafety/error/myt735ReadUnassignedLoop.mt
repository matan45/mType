// MYT-735: a variable is assigned before it is read.
function f(int n): int {
    int[] row;
    for (int i = 0; i < n; i++) { row = [i]; }
    return row.length;
}
print(f(1));
