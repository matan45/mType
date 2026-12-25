// MYT-749: assigned in both branches, or known in one and assigned in the other.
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

function pick(bool first): int {
    Node? k = null;
    if (first) { k = new Node(1); } else { k = new Node(2); }
    return k.v;
}

function known(int v): int {
    Node? k = find(v);
    if (k != null) { print("found " + k.v); } else { k = new Node(20); }
    return k.v;
}

function conditional(bool first): int {
    Node? k = first ? new Node(3) : new Node(4);
    return k.v;
}

function both(Node? a, Node? b): int {
    if (a == null || b == null) { return -1; }
    return a.v + b.v;
}

print(pick(true) + " " + pick(false));
print(known(6));
print(known(-1));
print(conditional(true) + " " + conditional(false));
print(both(find(1), find(2)) + " " + both(find(1), find(-1)));

// Expected output:
// 1 2
// found 6
// 6
// 20
// 3 4
// 3 -1
