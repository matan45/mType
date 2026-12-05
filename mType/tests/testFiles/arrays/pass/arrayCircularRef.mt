// Test circular references in object arrays
import * from "../../lib/exceptions/Exception.mt";

// MYT-624: a nullable result that is known to be set where it is read. Turns
// a `T?` into a `T`, and fails loudly if it is null after all.
function <T> linked(T? value): T {
    if (value == null) { throw new Exception("linked: unexpected null"); }
    return value;
}
print("Testing circular references");

class Node {
    public int value;
    public Node? next;

    constructor(int v) {
        value = v;
        next = null;
    }

    public function setNext(Node? n): void {
        next = n;
    }

    public function getValue(): int {
        return value;
    }
}

Node[] nodes = new Node[3];
nodes[0] = new Node(1);
nodes[1] = new Node(2);
nodes[2] = new Node(3);

// Create circular reference
nodes[0].setNext(nodes[1]);
nodes[1].setNext(nodes[2]);
nodes[2].setNext(nodes[0]);

print("Circular linked list in array:");
Node current = nodes[0];
for (int i = 0; i < 6; i++) {
    print("  Node value: " + current.getValue());
    current = linked<Node>(current.next);
}

print("Circular reference test completed");
