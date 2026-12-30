// MYT-749 error: one of the branches leaves null.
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

function f(bool c): int {
    Node? k = new Node(1);
    if (c) { k = find(-1); }
    return k.v;
}
print(f(true));
