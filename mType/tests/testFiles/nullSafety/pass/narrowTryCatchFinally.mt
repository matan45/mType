// MYT-749: a value is known after a try when the block and every catch leave
// one; what a finally block finds out holds after it.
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

function load(int v): Node {
    if (v < 0) { throw new Exception("no " + v); }
    return new Node(v);
}

function both(int v): int {
    Node? k = null;
    try { k = load(v); } catch (Exception e) { k = new Node(40); }
    return k.v;
}

function catchLeaves(int v): int {
    Node? k = null;
    try { k = load(v); } catch (Exception e) { return -1; }
    return k.v;
}

function inFinally(int v): int {
    Node? k = find(v);
    try { print("try " + v); } finally { if (k == null) { k = new Node(60); } }
    return k.v;
}

function keptThrough(int v): int {
    Node? k = find(v);
    if (k == null) { return -1; }
    try { load(-1); } catch (Exception e) { print(e.getMessage() + ", have " + k.v); } finally { print(k.v); }
    return k.v;
}

print(both(4) + " " + both(-4));
print(catchLeaves(5) + " " + catchLeaves(-5));
print(inFinally(6));
print(inFinally(-6));
print(keptThrough(7));

// Expected output:
// 4 40
// 5 -1
// try 6
// 6
// try -6
// 60
// no -1, have 7
// 7
// 7
