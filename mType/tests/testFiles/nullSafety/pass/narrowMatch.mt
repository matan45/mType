// MYT-749: every arm of a match ends with a value; `case null` leaves the
// others with one.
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

function every(Object o): int {
    Node? k = null;
    match (o) {
        case Node n -> { k = n; }
        default -> { k = new Node(50); }
    }
    return k.v;
}

function subject(int v): int {
    Node? k = find(v);
    match (k) {
        case null -> { return -1; }
        default -> { return k.v; }
    }
}

print(every(new Node(5)) + " " + every(new Object()));
print(subject(3) + " " + subject(-1));

// Expected output:
// 5 50
// 3 -1
