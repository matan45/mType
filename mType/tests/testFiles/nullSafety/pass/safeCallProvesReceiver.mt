// MYT-749: `a?.with(b) != null` says that a is not null, also when the
// arguments assign something else, and `(a = b) != null` that a is not.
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

function other(Node? a): int {
    Node? b = null;
    if (a?.with(b = new Node(7)) != null) { return a.v; }
    return eat(b) - 1;
}
function assigned(int v): int {
    Node? a = null;
    if ((a = find(v)) != null) { return a.v; }
    return -1;
}
function through(int v): int {
    Node? a = null;
    if ((a = find(v))?.with(null) != null) { return a.v; }
    return -1;
}
// A skipped call evaluated its receiver and none of its arguments.
function skipped(Node? a): int {
    Node? b = new Node(3);
    a?.with(b = null);
    return b == null ? -1 : b.v;
}

print(other(new Node(1)) + " " + other(null));
print(assigned(2) + " " + assigned(-2));
print(through(3) + " " + through(-3));
print(skipped(new Node(4)) + " " + skipped(null));
