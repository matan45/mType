// MYT-749: the overload of a call is chosen with what is known about an
// argument where it runs, and its result keeps the type of that overload.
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

function pick(Node n, int _a): int { return n.v; }
function pick(Object? _n, int _a): string { return "any"; }

function notNullFirst(): string {
    Node? k = new Node(1);
    int found = pick(k, eat(k = null));
    k = null;
    string any = pick(k, eat(k = new Node(2)));
    return found + any;
}
function second(Node? k): string {
    int after = pick(k == null ? new Node(3) : k, 0);
    return after + pick(k, 0);
}
print(notNullFirst());
print(second(null));
print(second(new Node(4)));
