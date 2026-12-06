// MYT-627: field `length` reads in hot code (JIT-compiled functions and OSR)
// give the interpreter's answer, and an array's `.length` in a hot loop is
// still the array length.
class Rope {
    public int length;
    public constructor(int n) { this.length = n; }
    public function size(): int { return this.length; }
}
function sum(Rope r, int n): int {
    int total = 0;
    for (int i = 0; i < n; i = i + 1) {
        total = total + r.length + r.size();
    }
    return total;
}

int acc = 0;
for (int k = 0; k < 200; k = k + 1) {
    acc = acc + sum(new Rope(k % 7), 50);
}
print(acc);

int[] arr = new int[3];
int alen = 0;
for (int j = 0; j < 5000; j = j + 1) {
    alen = alen + arr.length;
}
print(alen);

// Expected output:
// 59400
// 15000
