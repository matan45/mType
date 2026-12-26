// MYT-749 error: a store through the class name is a store to the field.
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

class Shop {
    public static Node? inst = null;
    public static function read(): int {
        if (inst != null) { Shop::inst = null; return inst.v; }
        return 0;
    }
}
Shop::inst = new Node(1);
print(Shop::read());
