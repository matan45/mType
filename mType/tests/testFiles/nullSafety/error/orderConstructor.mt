// MYT-749 error: the same for a constructor.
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
class Sum {
    public int total;
    public constructor(int a, Node n) { this.total = a + n.v; }
}

function f(): int {
    Node? k = new Node(1);
    return new Sum(eat(k = null), k).total;
}
print(f());
