// MYT-749 error: the label of case 1 did not run the assignment of case 2.
class Node {
    public int v;
    public Node? next = null;
    public constructor(int v) { this.v = v; }
    public function with(Node? _o): Node { return this; }
}
function find(int v): Node? {
    if (v < 0) { return null; }
    return new Node(v);
}
function eat(Node? o): int { return o == null ? 0 : o.v; }

function label(Node? _o, int n): int { return n; }
function f(int n): int {
    Node? k = null;
    switch (n) {
        case 1: return k.v;
        case label(k = new Node(1), 2): return k.v;
    }
    return 0;
}
print(f(1));
