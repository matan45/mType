// MYT-749 error: the loop assigns k after the use, so the use can see null in
// the second round.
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

function f(): int {
    Node? k = new Node(1);
    int sum = 0;
    for (int i = 0; i < 3; i++) {
        sum += k.v;
        k = find(-1);
    }
    return sum;
}
print(f());
