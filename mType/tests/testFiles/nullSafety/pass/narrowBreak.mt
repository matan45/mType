// MYT-749: what is known where a break leaves the loop counts after it, and
// a `while (true)` ends in no other way.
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

function firstAbove(int limit): int {
    Node? k = null;
    int i = 0;
    while (true) {
        k = find(i);
        if (k != null && k.v > limit) { break; }
        i++;
    }
    return k.v;
}

function breakOnNull(int v): int {
    Node? k = find(v);
    int rounds = 0;
    while (rounds < 3) {
        if (k == null) { break; }
        rounds += k.v;
    }
    return rounds;
}

function skipNulls(): int {
    int sum = 0;
    for (int i = -2; i < 3; i++) {
        Node? k = find(i);
        if (k == null) { continue; }
        sum += k.v;
    }
    return sum;
}

print(firstAbove(3));
print(breakOnNull(2));
print(breakOnNull(-1));
print(skipNulls());

// Expected output:
// 4
// 4
// 0
// 3
