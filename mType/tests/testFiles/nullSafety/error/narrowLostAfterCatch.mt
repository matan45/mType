// MYT-749 error: a catch block may start after any line of the try block.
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
function f(): int {
    Node? k = new Node(1);
    try {
        k = null;
        fail();
        k = new Node(2);
    } catch (Exception e) { return k.v; }
    return k.v;
}
print(f());
