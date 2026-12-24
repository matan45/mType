// `?.` in code that runs long enough to be compiled: null and a value meet on
// the operand stack behind each one.

import { Int } from "../../lib/primitives/Int.mt";

class Node {
    public int v;
    public string name;
    public Node? next = null;
    public constructor(int v) { this.v = v; this.name = "n" + v; }
    public function twice(): int { return v * 2; }
    public function step(): Node? { return next; }
}

value class Point {
    public int x;
    public constructor(int x) { this.x = x; }
}

class Holder {
    public Node? node = null;
    public Point? point = null;
    public function named(string name): bool { return node?.name == name; }   // small enough to be inlined
    public function isTwo(Int? n): bool { return n == 2; }
}

Node[] nodes = new Node[4];
for (int i = 0; i < 4; i += 2) {
    nodes[i] = new Node(i);
    nodes[i].next = new Node(i + 10);
}
nodes[2].next?.next = new Node(7);

function fields(Node[] nodes, int times): string {
    int values = 0; int nulls = 0; int depth = 0;
    for (int i = 0; i < times; i++) {
        Node? n = nodes[i % 4];
        if (n?.v == null) { nulls++; }
        if (n?.v == 2) { values++; }
        if (n?.next?.next?.v == 7) { depth++; }
    }
    return values + " " + nulls + " " + depth;
}
print(fields(nodes, 20000));

function calls(Node[] nodes, int times): string {
    int sum = 0; int missing = 0; int written = 0;
    for (int i = 0; i < times; i++) {
        Node? n = nodes[i % 4];
        if (n?.twice() != null && n != null) { sum += n.twice(); }
        if (n?.step()?.step() == null) { missing++; }
        n?.v = i % 8;
        if (n?.v == i % 8) { written++; }
    }
    return sum + " " + missing + " " + written;
}
print(calls(nodes, 20000));

function inlined(int times): string {
    Holder empty = new Holder();
    Holder full = new Holder();
    full.node = new Node(3);
    full.point = new Point(2);
    Int two = new Int(2);
    int named = 0; int twos = 0; int points = 0;
    for (int i = 0; i < times; i++) {
        Holder h = i % 3 == 0 ? empty : full;
        if (h.named("n3")) { named++; }
        if (h.isTwo(i % 2 == 0 ? two : null)) { twos++; }
        if (h.point?.x == 2) { points++; }
    }
    return named + " " + twos + " " + points;
}
print(inlined(20000));

// At the top level the loop itself is compiled.
int total = 0;
int none = 0;
for (int i = 0; i < 20000; i++) {
    Node? n = i % 5 == 0 ? null : nodes[2];
    if (n?.name == null) { none++; } else { total += 1; }
}
print(total + " " + none);
