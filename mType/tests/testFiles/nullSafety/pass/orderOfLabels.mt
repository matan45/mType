// MYT-749: the labels of a switch run one after the other until one is equal:
// a case knows what its own label and the ones before it assigned, default
// what all of them did. A label of a match counts for the arms after it too.
class Node {
    public int v;
    public Node? next = null;
    public constructor(int v) { this.v = v; }
    public function with(Node? _o): Node { return this; }
}
function find(int v): Node? {
    if (v < 0) { return null; }
    return new Node(v);
}
function eat(Node? o): int { return o == null ? 0 : o.v; }

function label(Node? _o, int n): int { return n; }

function ownLabel(int n): int {
    Node? k = null;
    switch (n) {
        case label(k = new Node(1), 1): return k.v;
        case label(k = new Node(2), 2): return k.v;
        default: return k.v * 10;
    }
}

function laterLabel(int n): int {
    Node? k = new Node(5);
    switch (n) {
        case 1: return k.v;
        case label(k = null, 2): return k == null ? -2 : k.v;
        default: return k == null ? -3 : k.v;
    }
}

function matchLabel(int n): int {
    Node? k = null;
    match (n) {
        case label(k = new Node(1), 1) -> return k.v;
        case label(k = new Node(2), 2) -> return k.v;
        default -> return k.v * 10;
    }
    return 0;
}

function matchLaterLabel(int n): int {
    Node? k = new Node(5);
    match (n) {
        case 1 -> return k.v;
        case label(k = null, 2) -> return eat(k);
        default -> return -3;
    }
    return 0;
}

print(ownLabel(1) + " " + ownLabel(2) + " " + ownLabel(3));
print(laterLabel(1) + " " + laterLabel(2) + " " + laterLabel(3));
print(matchLabel(1) + " " + matchLabel(2) + " " + matchLabel(3));
print(matchLaterLabel(1) + " " + matchLaterLabel(2) + " " + matchLaterLabel(3));
