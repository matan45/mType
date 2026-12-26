// MYT-749: the update of a `for` runs after the body, so it knows what the
// guards of the body made sure of.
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

function chain(int length): Node? {
    Node? head = null;
    for (int i = length; i > 0; i--) {
        Node made = new Node(i);
        made.next = head;
        head = made;
    }
    return head;
}
function guarded(Node? head): int {
    int total = 0;
    for (Node? n = head; ; n = n.next) {
        if (n == null) { break; }
        total += n.v;
    }
    return total;
}
function guardAfterWork(Node? head): int {
    int rounds = 0;
    for (Node? n = head; rounds < 100; n = n.next) {
        rounds++;
        if (n == null || n.v > 3) { return rounds; }
        if (n.v == 2) { continue; }
    }
    return -1;
}
function condition(Node? head): int {
    int total = 0;
    for (Node? n = head; n != null; n = n.next) {
        if (n.v == 2) { continue; }
        total += n.v;
    }
    return total;
}
print(guarded(chain(4)) + " " + guarded(null));
print(guardAfterWork(chain(9)) + " " + guardAfterWork(chain(2)));
print(condition(chain(4)));
int kept = 0;
for (int i = 0; i < 3000; i++) { kept += guarded(chain(3)); }
print(kept);
