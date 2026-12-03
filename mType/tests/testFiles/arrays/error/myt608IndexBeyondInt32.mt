// MYT-608: an index beyond the int32 range is out of bounds. The bounds check
// used to truncate the index to int, so 2^32 + 1 passed as 1 and the access
// then read past the end of the array (in both modes).
function at(int[] a, int i): int {
    return a[i];
}

int[] arr = new int[2];
int sum = 0;
for (int r = 0; r < 300; r = r + 1) {
    int i = 1;
    if (r == 299) { i = 4294967297; }
    sum = sum + at(arr, i);
}
print(sum);
