// Releasing the head of a long chain released every node inside the
// destructor of the one before it: 20000 nodes overflowed the native stack
// and ended the process.
class Node {
    public int value;
    public Node? next;
    constructor(int value, Node? next) { this.value = value; this.next = next; }
}
class Holder {
    public Object? held;
    constructor(Object? held) { this.held = held; }
}
value class Link {
    public Link? inner;
    public int depth;
    constructor(int depth) { this.inner = null; this.depth = depth; }
}
interface Step { function run(int x): int; }

function chain(int n): int {
    Node? head = null;
    for (int i = 0; i < n; i++) { head = new Node(i, head); }
    int length = 0;
    Node? at = head;
    while (at != null) { length = length + 1; at = at.next; }
    return length;
}
function replaced(int n): int {
    Node? head = null;
    for (int i = 0; i < n; i++) { head = new Node(i, head); }
    Node last = new Node(7, null);
    head = last;
    return last.value;
}
function holders(int n): int {
    Holder outer = new Holder(null);
    for (int i = 0; i < n; i++) { outer = new Holder(outer); }
    return n;
}
function values(int n): int {
    Link link = new Link(1);
    for (int i = 0; i < n; i++) { link.inner = link; }
    return link.depth;
}

print(chain(10));
print(chain(60000));
print(replaced(60000));
print(holders(60000));
print(values(20000));
print("done");
