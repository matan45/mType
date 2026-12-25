// MYT-749: a second variable of the same name is another one: what is known
// about it says nothing about the outer one, and the other way round.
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

interface Read { function get(): int; }

function shadowed(int v): int {
    Node? k = find(v);
    if (k == null) { return -1; }
    {
        Node? k = find(-1);
        if (k == null) { print("inner is null"); }
    }
    return k.v;
}

function captured(int v): int {
    Node? k = find(v);
    if (k == null) { return -1; }
    Read read = () -> k.v;
    return read.get();
}

print(shadowed(3));
print(captured(4));

// Expected output:
// inner is null
// 3
// 4
