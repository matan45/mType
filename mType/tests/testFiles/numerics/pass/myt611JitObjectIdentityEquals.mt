// MYT-611: `==` and `!=` on two object references compare identity in
// JIT-compiled code, as in the interpreter. The JIT's equality helper
// returned false for any two non-primitive values, so `a == a` was false
// once the function (300 calls) or the loop (3000 iterations) was compiled.
class Node {
    public int v;
    public constructor(int v) { this.v = v; }
}

function same(Node a, Node b): bool {
    return a == b;
}

function differ(Node a, Node b): bool {
    return a != b;
}

Node x = new Node(1);
Node y = new Node(1);
int sameSelf = 0;
int sameOther = 0;
int differSelf = 0;
int differOther = 0;
for (int i = 0; i < 300; i = i + 1) {
    if (same(x, x)) { sameSelf = sameSelf + 1; }
    if (same(x, y)) { sameOther = sameOther + 1; }
    if (differ(x, x)) { differSelf = differSelf + 1; }
    if (differ(x, y)) { differOther = differOther + 1; }
}
print(sameSelf);
print(sameOther);
print(differSelf);
print(differOther);

int loopSame = 0;
for (int i = 0; i < 3000; i = i + 1) {
    Node p = x;
    if (i % 2 == 0) { p = y; }
    if (p == x) { loopSame = loopSame + 1; }
}
print(loopSame);

// Expected output:
// 300
// 0
// 0
// 300
// 1500
