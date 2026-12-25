// MYT-754: exceptions out of an argument, a constructor and methods that took
// their arguments over and overwrote them.
import * from "../../lib/exceptions/Exception.mt";
class Node { public int id; public constructor(int id) { this.id = id; } }
class Pair {
    public Node a; public Node b;
    public constructor(Node a, Node b, int k) {
        this.a = a; a = b;
        if (k % 7 == 0) { throw new Exception("ctor " + k); }
        this.b = a;
    }
    public function pick(Node x, Node y, int k): Node { x = y; if (k % 5 == 0) { throw new Exception("pick " + k); } return x; }
    public static function st(Node x, Node y, int k): Node { x = y; if (k % 3 == 0) { throw new Exception("st " + k); } return x; }
}
function arg(int k): Node { if (k % 11 == 0) { throw new Exception("arg " + k); } return new Node(k); }
function round(int i): int {
    Node keep = new Node(i);
    Pair p = new Pair(keep, arg(i), i);
    Node r = p.pick(keep, p.b, i);
    Node s = Pair::st(r, keep, i);
    return keep.id + p.a.id + p.b.id + r.id + s.id;
}
int sum = 0; int caught = 0; int texts = 0;
for (int i = 1; i < 4000; i++) {
    try { sum = sum + round(i); }
    catch (Exception e) { caught = caught + 1; if (i > 3990) { print(e.getMessage()); } }
}
print(sum); print(caught);
int hot = 0;
for (int i = 1; i < 4000; i++) { if (i % 3 != 0 && i % 5 != 0 && i % 7 != 0 && i % 11 != 0) { hot = hot + round(i); } }
print(hot);
