// MYT-749 error: a check in a case says nothing when another one ran.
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

function f(int n, int v): int {
    Node? k = find(v);
    switch (n) {
        case 1:
            if (k == null) { return -1; }
            break;
        default: break;
    }
    return k.v;
}
print(f(2, -1));
