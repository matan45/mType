// MYT-718: a bare call of the class's own method may return null when the
// method says so, as `this.find()`.
class Node {
    public int value = 1;
    public constructor() {}
}

class A {
    public constructor() {}
    public function find(): Node? { return null; }
    public function f(): int { Node n = find(); return n.value; }
}

print(new A().f());
