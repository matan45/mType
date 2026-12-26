// MYT-749 error: the receiver runs before the arguments.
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
class Adder {
    public constructor() { }
    public function after(int _a): Adder { return this; }
    public function need(Node n): int { return n.v; }
}

function f(): int {
    Node? k = new Node(1);
    return new Adder().after(eat(k = null)).need(k);
}
print(f());
