// MYT-743: callees small enough to be inlined have a line of their own in the
// trace, with the place of the call, as when they are called.
import * from "../../lib/exceptions/Exception.mt";
import * from "../../lib/exceptions/RuntimeException.mt";
import * from "../../lib/exceptions/IndexOutOfBoundsException.mt";
import * from "../../lib/exceptions/NullPointerException.mt";

class Cells {
    public static function at(int[] cells, int index): int { return cells[index]; }
    public static function doubled(int[] cells, int index): int { return Cells::at(cells, index) * 2; }
}
class Node {
    public int value;
    public int[] numbers;
    public constructor(int value) { this.value = value; this.numbers = new int[3]; }
    public function get(): int { return this.value; }
    public function at(int index): int { return this.numbers[index]; }
    public function sum(int index): int { return this.get() + this.at(index); }
}
class Leaf extends Node {
    public constructor(int value) : super(value) {}
    @Override
    public function at(int index): int { return this.value + this.numbers[index + 0]; }
}

function straight(int[] cells, int n): int { int a = Cells::at(cells, n); return a + Cells::at(cells, 1); }
function second(int[] cells, int n): int { return Cells::at(cells, 1) + Cells::at(cells, n); }
function deeper(int[] cells, int n): int { return Cells::doubled(cells, n); }
function method(Node node, int n): int { return node.get() + node.at(n); }
function nested(Node node, int n): int { return node.sum(n); }
function either(Node node, int n): int { int s = node.at(n); return s; }
function receiver(Node[] nodes, int n): int { return nodes[n].get() + 1; }
function field(Node[] nodes, int n): int { return nodes[n].value + 1; }

int[] cells = new int[3];
Node node = new Node(4);
Node leaf = new Leaf(6);
Node[] nodes = new Node[4];
for (int i = 0; i < 3; i++) { nodes[i] = node; }

function run(int kind, int n): int {
    if (kind == 0) { return straight(cells, n); }
    if (kind == 1) { return second(cells, n); }
    if (kind == 2) { return deeper(cells, n); }
    if (kind == 3) { return method(node, n); }
    if (kind == 4) { return nested(node, n); }
    if (kind == 5) { return either(n % 2 == 0 ? node : leaf, n); }
    if (kind == 6) { return receiver(nodes, n); }
    if (kind == 7) { return field(nodes, n); }
    return 0;
}

for (int kind = 0; kind < 8; kind++) {
    int sum = 0;
    for (int round = 0; round < 6; round++) {
        for (int n = 0; n < 4; n++) {
            // The last round fails, when all of it is compiled.
            if (n == 3 && round < 5) { continue; }
            try {
                sum = sum + run(kind, n);
            } catch (Exception e) {
                print(e.getMessage());
                print(e.getStackTrace());
            }
        }
    }
    print(sum);
}
