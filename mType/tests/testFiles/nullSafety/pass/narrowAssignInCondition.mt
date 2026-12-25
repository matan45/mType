// MYT-749: `(k = next()) != null` says that k is not null.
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

int position = -1;
function next(): Node? {
    position++;
    return position > 3 ? null : new Node(position);
}

function sum(): int {
    int total = 0;
    Node? k = null;
    while ((k = next()) != null) { total += k.v; }
    return total;
}

function once(int v): int {
    Node? k = null;
    if ((k = find(v)) == null) { return -1; }
    return k.v;
}

function second(Node? a, int v): int {
    Node? k = null;
    if (a != null && (k = find(v)) != null) { return a.v + k.v; }
    return 0;
}

print(sum());
print(once(5) + " " + once(-1));
print(second(find(1), 2) + " " + second(find(-1), 2) + " " + second(find(1), -2));

// Expected output:
// 6
// 5 -1
// 3 0 0
