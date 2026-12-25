// MYT-749 error: the body of a loop may not run at all.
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

function f(int[] all, int v): int {
    Node? k = find(v);
    for (int one : all) {
        if (k == null) { return -1; }
    }
    return k.v;
}
print(f(new int[0], -1));
