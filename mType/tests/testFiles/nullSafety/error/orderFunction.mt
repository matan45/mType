// MYT-749 error: a later argument reads what an earlier one set to null.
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
function need(int a, Node n): int { return a + n.v; }

function f(): int {
    Node? k = new Node(1);
    return need(eat(k = null), k);
}
print(f());
