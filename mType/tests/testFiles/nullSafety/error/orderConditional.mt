// MYT-749 error: a branch of an argument runs after the ones before it.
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
    return need(eat(k = null), find(1) != null ? k : new Node(1));
}
print(f());
