// MYT-749 error: a check in one branch says nothing after the other.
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

function f(bool c, int v): int {
    Node? k = find(v);
    if (c) { print("c"); } else { if (k == null) { return -1; } }
    return k.v;
}
print(f(true, -1));
