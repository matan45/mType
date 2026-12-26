// MYT-749 error: a value label that is not equal has run.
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
    Node? k = new Node(1);
    match (n) {
        case label(k = null, 1) -> return 0;
        case 2 -> return k.v;
    }
    return 0;
}
print(f(2));
