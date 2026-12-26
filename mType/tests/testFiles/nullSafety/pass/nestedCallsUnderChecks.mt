// MYT-749: overloaded calls in the branches of conditionals, 18 deep, where
// each level is checked with what is known there. Compiles at once: what was
// inferred in a state is kept for it.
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

function pick(Node n): Node { return n; }
function pick(Object? _n): Node? { return null; }

function checks(Node? k): int {
    Node found = pick(k != null ? pick(k != null ? pick(k != null ? pick(k != null ? pick(k != null ? pick(k != null ? pick(k != null ? pick(k != null ? pick(k != null ? pick(k != null ? pick(k != null ? pick(k != null ? pick(k != null ? pick(k != null ? pick(k != null ? pick(k != null ? pick(k != null ? pick(k != null ? k : new Node(1)) : new Node(1)) : new Node(1)) : new Node(1)) : new Node(1)) : new Node(1)) : new Node(1)) : new Node(1)) : new Node(1)) : new Node(1)) : new Node(1)) : new Node(1)) : new Node(1)) : new Node(1)) : new Node(1)) : new Node(1)) : new Node(1)) : new Node(1));
    return found.v;
}
function stores(Node? k): int {
    Node found = pick((k = null) == null ? pick((k = new Node(20)) != null ? pick((k = null) == null ? pick((k = new Node(18)) != null ? pick((k = null) == null ? pick((k = new Node(16)) != null ? pick((k = null) == null ? pick((k = new Node(14)) != null ? pick((k = null) == null ? pick((k = new Node(12)) != null ? pick((k = null) == null ? pick((k = new Node(10)) != null ? pick((k = null) == null ? pick((k = new Node(8)) != null ? pick((k = null) == null ? pick((k = new Node(6)) != null ? pick((k = null) == null ? pick((k = new Node(4)) != null ? k : new Node(0)) : new Node(1)) : new Node(2)) : new Node(3)) : new Node(4)) : new Node(5)) : new Node(6)) : new Node(7)) : new Node(8)) : new Node(9)) : new Node(10)) : new Node(11)) : new Node(12)) : new Node(13)) : new Node(14)) : new Node(15)) : new Node(16)) : new Node(17));
    return found.v;
}
print(checks(new Node(3)) + " " + checks(null));
print(stores(null));
