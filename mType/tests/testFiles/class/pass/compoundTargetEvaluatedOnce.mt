// `receiver.field op= value` evaluates the receiver once, before the value.

string trace = "";

function traced(string name, int value): int {
    trace += name + " ";
    return value;
}

function report(string label, string result): void {
    print(label + ": " + trace + "-> " + result);
    trace = "";
}

value class Point {
    public int x;
    public int y;
    public constructor(int x, int y) { this.x = x; this.y = y; }
}

value class Line {
    public Point start;
    public Point end;
    public constructor(Point start, Point end) { this.start = start; this.end = end; }
}

class Base {
    public static int total = 1;
    protected int stock = 10;
}

class Node extends Base {
    public int v = 1;
    public string name = "n";
    public float f = 1.5;
    public Point p = new Point(1, 2);
    public Line line = new Line(new Point(1, 2), new Point(3, 4));
    public Node? next = null;
    public int[] cells = [1, 2, 3];

    public function me(): Node {
        trace += "me ";
        return this;
    }

    public function bump(): void {
        me().v += 2;
        this.me().v *= 3;
        this.v -= 1;
        v += 1;
        me().p.x += 5;
        super.stock += traced("value", 7);
        total += traced("value", 1);
        Node::total *= 4;
        int i = 0;
        this.cells[i++] += 10;
        cells[i++] += 20;
        report("inside", this.v + " " + this.p.x + " " + this.stock + " " + total + " " + cells[0] + " " + cells[1]
            + " i=" + i);
        int before = super.stock++;
        int after = --super.stock;
        super.stock--;
        report("super.stock++", before + " " + after + " " + this.stock);
    }
}

Node node = new Node();
Node other = new Node();
node.next = other;

function get(): Node {
    trace += "get ";
    return node;
}

function pick(Node[] all, int index): Node {
    trace += "pick ";
    return all[index];
}

get().v += traced("value", 3);
report("f().v += g()", "" + node.v);
get().v -= 1;
get().v *= 5;
get().v /= 2;
get().v %= 4;
report("f().v, every operator", "" + node.v);
get().name += "!";
get().name += traced("value", 5);
report("f().name +=", node.name);
get().f += 1;
report("f().f += int", "" + node.f);
get().p.x += 5;
report("f().p.x +=, a value object", node.p.x + " " + node.p.y);
get().line.end.y += 5;
report("f().line.end.y +=", node.line.start.y + " " + node.line.end.y);
get().cells[traced("index", 1)] += traced("value", 8);
report("f().cells[g()] += h()", "" + node.cells[1]);
Node[] all = [node, other];
pick(all, traced("index", 1)).v += 40;
report("pick(all, f()).v +=", node.v + " " + other.v);
((Node) get()).v += 1;
report("((Node) f()).v +=", "" + node.v);
new Node().v += 1;
Node::total += traced("value", 1);
report("Node::total +=", "" + Node::total);

int before = get().v++;
int after = ++get().v;
report("f().v++", before + " " + after);
get().p.y--;
report("f().p.y--", "" + node.p.y);

other.bump();

// Plain names read and write as before.
int local = 1;
local += (local = 5);
node.v += (node.v = 100);
report("the left side is read first", local + " " + node.v);
