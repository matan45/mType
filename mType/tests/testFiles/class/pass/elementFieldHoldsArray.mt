// The field of an element holds the array the element is in, and the store
// drops it: the element outlives the store.
class Node {
    public Node[]? all;
    public int n;
    public constructor(int n) { this.n = n; }
}

function <T extends Node> clear(T[] nodes): void { nodes[0].all = null; }

// The array is reachable through the field only.
function dropThroughField(Node start): int {
    start.all = [new Node(1), new Node(2)];
    Node[]? inner = start.all;
    if (inner != null) {
        inner[0].all = inner;
        start.all = null;
        inner[0].all = null;
        return inner[1].n;
    }
    return 0;
}

function dropLocal(): int {
    Node[] nodes = [new Node(7)];
    nodes[0].all = nodes;
    nodes[0].all = null;
    return nodes[0].n;
}

// Nothing but the call's own operand holds the array.
function make(int n): Node[] {
    Node[] nodes = [new Node(n)];
    nodes[0].all = nodes;
    return nodes;
}

function dropTemporary(int n): void { make(n)[0].all = null; }

Node start = new Node(0);
int sum = 0;
for (int i = 0; i < 5000; i++) {
    sum += dropThroughField(start) + dropLocal();
    dropTemporary(i);
    clear<Node>(make(i));
}
print(sum);
print(start.all == null);
