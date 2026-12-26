// MYT-749 error: the body may set the variable to null after the guard.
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

function f(Node? head): int {
    int total = 0;
    for (Node? n = head; ; n = n.next) {
        if (n == null) { break; }
        total += n.v;
        n = null;
    }
    return total;
}
print(f(new Node(1)));
