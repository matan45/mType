// MYT-749 error: a T may stand for a `Node?`.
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

class Slot<T> {
    public constructor() { }
    public function read(T x): string {
        T? k = null;
        k = x;
        return k.toString();
    }
}
print(new Slot<Node?>().read(null));
