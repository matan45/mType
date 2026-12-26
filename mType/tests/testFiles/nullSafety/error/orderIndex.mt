// MYT-749 error: the index of a store runs before the value.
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
function first(Node n): int { return n.v; }
Node?[] some = [new Node(1)];

function f(): int {
    Node? k = new Node(1);
    return first(some[eat(k = null)] = k);
}
print(f());
