// MYT-627: compiled by BytecodeOptimizationTestSuite, which checks that
// `a.length` on an int[] parameter still fuses to ARRAY_LENGTH_LOCAL and that
// `this.length` on a class with a `length` field reads the field (no
// ARRAY_LENGTH* in Rope::size).
class Rope {
    public int length;
    public constructor(int n) { this.length = n; }
    public function size(): int { return this.length; }
}
function arrayLen(int[] a): int { return a.length; }

print(arrayLen(new int[3]));
print(new Rope(5).size());

// Expected output:
// 3
// 5
