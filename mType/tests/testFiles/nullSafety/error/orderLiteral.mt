// MYT-749 error: the elements of a literal run in their order.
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
function last(Node[] all): int { return all[all.length - 1].v; }

function f(): int {
    Node? k = new Node(1);
    return last([new Node(eat(k = null)), k]);
}
print(f());
