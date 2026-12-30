// MYT-749: narrowed values in compiled code, in a function and in a loop at
// the top level.
class Node {
    public int v;
    public Node? next = null;
    public constructor(int v) { this.v = v; }
    public function twice(): int { return this.v * 2; }
}

function find(int v): Node? {
    if (v < 0) { return null; }
    return new Node(v);
}

function sum(int rounds): int {
    int total = 0;
    for (int i = 0; i < rounds; i++) {
        Node? k = find(i % 3 - 1);
        if (k == null) { k = new Node(10); }
        total += k.v;
        k = i % 2 == 0 ? new Node(1) : new Node(2);
        total += k.v;
    }
    return total;
}

print(sum(30000));
Node? last = null;
for (int i = 0; i < 30000; i++) {
    if (last == null) { last = new Node(0); }
    last.v += 1;
}
print(last == null ? 0 : last.v);

// Expected output:
// 155000
// 30000
