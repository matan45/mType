// `.length` after a join: the array comes from either path, so the length
// instruction must not be fused with the load on one of them.
function chosen(int[] xs, int[] ys, bool c): int { return (c ? xs : ys).length; }
function scaled(int[] xs, int[] ys, bool c): int { return (c ? xs : ys).length * (c ? ys : xs).length; }
function text(int[] xs, bool c): string { return "n" + (c ? xs : xs).length; }

int[] a = [1, 2, 3];
int[] b = [4, 5];
print(chosen(a, b, true));
print(chosen(a, b, false));
print(scaled(a, b, true));
print(text(a, true));
int sum = 0;
for (int i = 0; i < 400; i++) { sum = sum + chosen(a, b, i % 3 == 0) * 10 + scaled(a, b, i % 2 == 0); }
print(sum);
