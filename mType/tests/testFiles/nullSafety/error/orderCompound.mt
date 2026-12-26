// MYT-749 error: the index of `a[i] += v` runs before the value.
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

function f(): int {
    Node? k = new Node(1);
    int[] counts = [1, 2];
    counts[eat(k = null)] += k.v;
    return counts[0];
}
print(f());
