// MYT-749: a loop ends when its condition is false, so `while (k == null)`
// leaves a value in k.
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

function untilFound(): int {
    Node? k = null;
    int tries = -3;
    while (k == null) { k = find(tries); tries++; }
    return k.v + tries;
}

function doUntil(): int {
    Node? k = null;
    int tries = -2;
    do { k = find(tries); tries++; } while (k == null);
    return k.v + tries * 10;
}

function forUntil(): int {
    Node? k = null;
    for (int i = -2; k == null; i++) { k = find(i); }
    return k.v;
}

function list(): int {
    Node first = new Node(1);
    first.next = new Node(2);
    int sum = 0;
    for (Node? at = first; at != null; at = at.next) { sum += at.v; }
    return sum;
}

function keptThrough(int v): int {
    Node? k = find(v);
    if (k == null) { return -1; }
    int sum = 0;
    for (int i = 0; i < 3; i++) { sum += k.v; }
    while (sum < 20) { sum += k.v; }
    return sum;
}

print(untilFound());
print(doUntil());
print(forUntil());
print(list());
print(keptThrough(4));

// Expected output:
// 1
// 10
// 0
// 3
// 20
