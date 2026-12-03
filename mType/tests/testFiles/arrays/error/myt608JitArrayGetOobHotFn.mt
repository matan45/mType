// MYT-608: an out-of-bounds read in a JIT-compiled function raises the
// interpreter's error. `at` is compiled after 100 calls; the 300th call reads
// index 5 of a 2-element array. The JIT used to read past the end of the
// array (a garbage number for int arrays, a crash for object arrays).
function at(int[] a, int i): int {
    return a[i];
}

int[] arr = new int[2];
int sum = 0;
for (int r = 0; r < 300; r = r + 1) {
    int i = r % 2;
    if (r == 299) { i = 5; }
    sum = sum + at(arr, i);
}
print(sum);
