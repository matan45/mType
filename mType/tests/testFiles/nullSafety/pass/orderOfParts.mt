// MYT-749: the parts of an expression run from left to right. What one of them
// assigns counts for the ones after it, and for the ones before it not yet.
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

interface IAdd { function add(int a, Node n): int; }
class Adder implements IAdd {
    public int total = 0;
    public Node must = new Node(0);
    public constructor() { }
    public function add(int a, Node n): int { return a + n.v; }
    public static function sum(int a, Node n): int { return a + n.v; }
    public function keep(int a): Adder { this.total += a; return this; }
}
class Sum {
    public int total;
    public constructor(int a, Node n) { this.total = a + n.v; }
}
function add(int a, Node n): int { return a + n.v; }
function before(Node n, int a): int { return n.v * 10 + a; }
function <T> second(int _a, T value): T { return value; }

function valueThenRead(): string {
    Node? k = null;
    string all = "" + add(eat(k = new Node(1)), k);
    k = null;
    all = all + " " + new Adder().add(eat(k = new Node(2)), k);
    k = null;
    all = all + " " + Adder::sum(eat(k = new Node(3)), k);
    k = null;
    all = all + " " + new Sum(eat(k = new Node(4)), k).total;
    k = null;
    IAdd adder = new Adder();
    all = all + " " + adder.add(eat(k = new Node(5)), k);
    k = null;
    IAdd made = (a, n) -> a * n.v;
    all = all + " " + made.add(eat(k = new Node(6)), k);
    k = null;
    all = all + " " + second(eat(k = new Node(7)), k).v;
    return all;
}

function valueThenReadInOtherPlaces(): string {
    Node? k = null;
    string all = "" + (eat(k = new Node(1)) + k.v);
    k = null;
    all = all + " " + new Adder().keep(eat(k = new Node(2))).add(1, k);
    k = null;
    Node[] pair = [new Node(eat(k = new Node(3))), k];
    all = all + " " + pair[1].v;
    k = null;
    pair[eat(k = new Node(1))] = k;
    all = all + " " + pair[1].v;
    k = null;
    int[] counts = [10, 20];
    counts[eat(k = new Node(1))] += k.v;
    all = all + " " + counts[1];
    k = null;
    new Adder().keep(eat(k = new Node(6))).must = k;
    int seven = eat(k = new Node(7)) > 0 ? k.v : 0;
    all = all + " " + seven;
    k = null;
    all = all + " " + add(0, eat(k = new Node(8)) > 0 ? k : new Node(0));
    return all;
}

function readThenNull(): string {
    Node? k = new Node(1);
    string all = "" + before(k, eat(k = null));
    k = new Node(2);
    all = all + " " + (k.v + eat(k = null));
    k = new Node(3);
    all = all + " " + k.with(k = null).v;
    k = new Node(4);
    Node[] pair = [k, new Node(eat(k = null))];
    all = all + " " + pair[0].v;
    k = new Node(5);
    Node kept = k.with(null);
    all = all + " " + before(kept, eat(k = null));
    return all;
}

print(valueThenRead());
print(valueThenReadInOtherPlaces());
print(readThenNull());
