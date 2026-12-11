// MYT-600: the call-site lookahead accepts `[]` only directly after a type and
// directly followed by `]`, so comparisons that index arrays stay comparisons.
// A `>>` closing more lists than are open is a shift, not the end of type
// arguments (`f < A >> y`).

function both(bool a, bool b): bool {
    return a && b;
}

int i = 1;
int[] n = [5, 0];
int[] idx = [0];
print(both(i < n[0], n[1] > i));
print(i < n[idx[0]]);
int f = 2;
int A = 64;
int y = 3;
print(f < A >> y);

// Expected output:
// false
// true
// true
