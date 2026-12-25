// MYT-749 error: a check in an arm of a match says nothing when another one ran.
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
    match (n) {
        case 1 -> { if (k == null) { return -1; } }
        default -> { print("other"); }
    }
    return k.v;
}
print(f(2, -1));
