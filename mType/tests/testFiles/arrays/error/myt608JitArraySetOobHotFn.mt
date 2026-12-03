// MYT-608: an out-of-bounds store (negative index) in a JIT-compiled
// function raises the interpreter's error instead of writing outside the
// array. One unsigned compare covers negative indices.
function put(int[] a, int i, int v): void {
    a[i] = v;
}

int[] arr = new int[3];
for (int r = 0; r < 300; r = r + 1) {
    int i = r % 3;
    if (r == 299) { i = -1; }
    put(arr, i, r);
}
print(arr[0]);
