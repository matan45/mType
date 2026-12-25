// MYT-749: `if (k == null) { k = ...; }` leaves a value in k: both ways to the
// line after it do.
class Node {
    public int v;
    public Node? next = null;
    public constructor(int v) { this.v = v; }
    public function twice(): int { return this.v * 2; }
}

function find(int v): Node? {
    if (v < 0) { return null; }
    return new Node(v);
}

function orDefault(int v): int {
    Node? k = find(v);
    if (k == null) { k = new Node(100); }
    return k.v;
}

function declared(): int {
    Node? k = new Node(7);
    int sum = k.v;
    k = new Node(8);
    return sum + k.twice();
}

function chained(int v): int {
    Node? k = find(v);
    if (k == null) { k = find(5); }
    if (k == null) { k = new Node(1); }
    return k.v;
}

print(orDefault(3));
print(orDefault(-1));
print(declared());
print(chained(-1));

Node? top = find(-1);
if (top == null) { top = new Node(9); }
print(top.v);

// Expected output:
// 3
// 100
// 23
// 5
// 9
