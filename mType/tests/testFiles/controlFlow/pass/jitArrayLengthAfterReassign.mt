// MYT-738: compiled code kept a length it had read before a loop for the loop's
// condition and body, also when the loop gives the variable another array.
function lengths(int[] a, int[] b): int {
    int n = a.length;
    int digits = 0;
    int i = 0;
    while (i < 6) {
        digits = digits * 10 + a.length;
        a = b;
        i = i + 1;
        if (i == 3) { b = new int[7]; }
    }
    return digits + n;
}
int t = 0;
for (int i = 0; i < 400; i++) { t = (t + lengths(new int[2], new int[5])) % 1000003; }
print(t);
print(lengths(new int[2], new int[5]));
