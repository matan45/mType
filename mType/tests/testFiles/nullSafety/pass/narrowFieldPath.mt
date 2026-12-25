// MYT-749: the same for a field: of `this`, by its bare name, of another
// object, and a path of two fields. `k?.next != null` is also about k.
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

class Holder {
    private Node? cache = null;
    public Node? open = null;
    public constructor() { }

    public function get(): Node {
        if (this.cache == null) { this.cache = new Node(1); }
        return this.cache;
    }

    public function bare(): int {
        cache = new Node(2);
        return cache.v + this.cache.twice();
    }
}

function fill(Holder h): int {
    if (h.open == null) { h.open = new Node(3); }
    if (h.open.next == null) { h.open.next = new Node(4); }
    return h.open.v + h.open.next.v;
}

function safe(Node? k): int {
    if (k?.next != null) { return k.v + k.next.v; }
    return k == null ? -1 : k.v;
}

Holder holder = new Holder();
print(holder.get().v);
print(holder.bare());
print(fill(holder));
Node pair = new Node(5);
print(safe(pair));
pair.next = new Node(6);
print(safe(pair));
print(safe(null));

// Expected output:
// 1
// 6
// 7
// 5
// 11
// -1
