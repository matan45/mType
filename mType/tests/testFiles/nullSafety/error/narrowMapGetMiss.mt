// MYT-749 error: `get` of a map gives null for a key it does not have, so a
// variable that takes its result still has to be checked.
import * from "../../lib/collections/HashMap.mt";
import * from "../../lib/primitives/String.mt";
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

HashMap<String, Node> all = new HashMap<String, Node>();
Node? k = all.get("none");
print(k.v);
