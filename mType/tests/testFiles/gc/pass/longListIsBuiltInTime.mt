// A list that grows at its head, and its nodes stay in use. Each collection
// walked the whole list, and the next one began at once.
class Node {
    public Node? next;
    public int value;
    public constructor(int value, Node? next) { this.value = value; this.next = next; }
}

function build(int count): Node {
    Node head = new Node(0, null);
    for (int i = 1; i < count; i++) { head = new Node(i, head); }
    return head;
}

function lengthOf(Node head): int {
    int length = 0;
    Node? at = head;
    while (at != null) { length = length + 1; at = at.next; }
    return length;
}

print(lengthOf(build(200000)));

// Expected output:
// 200000
