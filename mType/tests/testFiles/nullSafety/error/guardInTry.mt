// MYT-749 error: the block of a try may have failed before the check.
import * from "../../lib/exceptions/Exception.mt";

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

function fail(): void { throw new Exception("failed"); }
function f(int v): int {
    Node? k = find(v);
    try {
        fail();
        if (k == null) { return -1; }
    } catch (Exception e) { print(e.getMessage()); }
    return k.v;
}
print(f(-1));
