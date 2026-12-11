// MYT-635: HashMap's `new K[capacity]` (K its type parameter) built the
// array as one of a user class that happens to be named K: a SoA array whose
// fresh slots are not null, so put() probed forever. A type parameter's
// array is plain storage now, whatever classes exist.
import * from "../../lib/collections/HashMap.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";

class K {
    int a;
    constructor(int a) { this.a = a; }
    public function hashCode(): int { return this.a; }
    public function equals(K o): bool { return this.a == o.a; }
}

HashMap<K, Int> u = new HashMap<K, Int>();
u.put(new K(1), 2);
print(u.size());

// Past the first resize (32 slots, 3/4 load).
for (int i = 2; i <= 40; i++) {
    u.put(new K(i), i * 10);
}
print("size " + u.size());
print("get 1 " + u.get(new K(1)));
print("get 40 " + u.get(new K(40)));
print("contains 41 " + u.containsKey(new K(41)));

// With a class named K, a map keyed by another type works too (its key
// array is also built by `new K[capacity]`).
HashMap<String, Int> words = new HashMap<String, Int>();
words.put("a", 1);
words.put("b", 2);
print("words " + words.size() + " " + words.get("b"));

// Expected output:
// 1
// size 40
// get 1 2
// get 40 400
// contains 41 false
// words 2 2
