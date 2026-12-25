// MYT-749 error: a store through `?.` changes the field as any other does.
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

function f(Node? k): int {
    if (k == null || k.next == null) { return -1; }
    k?.next = null;
    return k.next.v;
}
Node first = new Node(1);
first.next = new Node(2);
print(f(first));
