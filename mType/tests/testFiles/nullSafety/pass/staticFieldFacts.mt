// MYT-749: a static field is one place, whatever it is called: `inst`,
// `Shop::inst` or, through a subclass, `Branch::inst`.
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
    public static function checked(): int {
        if (inst == null) { return -1; }
        return Shop::inst.v;
    }
    public static function stored(): int {
        Shop::inst = new Node(4);
        return inst.v;
    }
}
class Branch extends Shop { }

function outside(): int {
    if (Branch::inst != null) { return Shop::inst.v + Branch::inst.v; }
    return 0;
}
function assigned(): int {
    Branch::inst = new Node(6);
    return Shop::inst.v;
}
print(Shop::checked());
print(outside());
print(Shop::stored());
print(outside());
print(assigned());
