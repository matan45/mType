// MYT-749 error: a label that sets the subject ends what the arms say about it.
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

function other(Node? _o): Node { return new Node(9); }
function f(Node? k): int {
    match (k) {
        case other(k = null) -> return 0;
        case Node _n -> return k.v;
    }
    return -1;
}
print(f(new Node(1)));
