// MYT-608: a negative array size in a JIT-compiled function raises the
// interpreter's error. The JIT used to allocate from the size cast to size_t.
function make(int n): int {
    int[] a = new int[n];
    return a.length;
}

int sum = 0;
for (int r = 0; r < 300; r = r + 1) {
    int n = 2;
    if (r == 299) { n = -1; }
    sum = sum + make(n);
}
print(sum);
