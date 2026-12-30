// MYT-749 error: the argument of the safe call sets the receiver to null.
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

function f(Node? a): int {
    if (a?.with(a = null) != null) { return a.v; }
    return 0;
}
print(f(new Node(1)));
