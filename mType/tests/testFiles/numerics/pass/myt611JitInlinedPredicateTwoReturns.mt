// MYT-611: a branch on the result of an inlined method that returns from two
// places. The two return paths join with different registers, so the branch
// reads its condition from memory.
class Gate {
    public int limit;
    public constructor(int limit) { this.limit = limit; }
    public function open(int v): bool {
        if (v < this.limit) { return true; }
        return false;
    }
}

Gate gate = new Gate(1000);
int opened = 0;
float sum = 0.0;
for (int i = 0; i < 3000; i = i + 1) {
    float step = 2.0;
    if (gate.open(i)) { step = 0.5; }
    if (gate.open(i)) { opened = opened + 1; }
    sum = sum + step;
}
print(opened);
print(sum);

// Expected output:
// 1000
// 4500
