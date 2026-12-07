// MYT-635: a user class named V, like HashMap's value type parameter. Its
// `new V[capacity]` is plain storage whether V stands for the class V or for
// another type.
import * from "../../lib/collections/HashMap.mt";
import * from "../../lib/primitives/Int.mt";

class V {
    public int a;
    constructor(int a) { this.a = a; }
    public function hashCode(): int { return this.a; }
    public function equals(V o): bool { return this.a == o.a; }
}

// V as the value type.
HashMap<Int, V> byId = new HashMap<Int, V>();
for (int i = 0; i < 40; i++) {
    byId.put(new Int(i), new V(i * 2));
}
print("by id " + byId.size() + " " + byId.get(new Int(7)).a + " " + byId.get(new Int(39)).a);

// V as the key type: the Int values go into the array built as `new V[...]`.
HashMap<V, Int> byV = new HashMap<V, Int>();
for (int i = 0; i < 40; i++) {
    byV.put(new V(i), new Int(i + 100));
}
print("by v " + byV.size() + " " + byV.get(new V(5)) + " " + byV.containsKey(new V(40)));

// Expected output:
// by id 40 14 78
// by v 40 105 false
