// MYT-749 error: the same through a subclass, whose name used to give no type.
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

class Shop { public static Node? inst = null; }
class Branch extends Shop { }
print(Branch::inst.v);
