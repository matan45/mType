// MYT-749: a branch that returns or throws does not get to the line after it.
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

function elseReturns(int v): int {
    Node? k = find(v);
    if (k != null) { print("found"); } else { return -1; }
    return k.v;
}

function elseIf(int v): int {
    Node? k = find(v);
    if (k == null) { return -1; } else if (k.v > 5) { print("large"); }
    return k.v;
}

function exitKeepsAssignment(int v): int {
    Node? k = null;
    if (v < 0) { return -1; } else { k = new Node(v); }
    return k.v;
}

print(elseReturns(4) + " " + elseReturns(-1));
print(elseIf(6) + " " + elseIf(-1));
print(exitKeepsAssignment(8));

// Expected output:
// found
// 4 -1
// large
// 6 -1
// 8
