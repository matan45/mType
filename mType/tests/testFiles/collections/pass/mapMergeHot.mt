// MYT-575 hot variant: word counting with merge and a memo cache with
// getOrDefault/put, 3000 rounds on a native-store (String keys) and a
// script-backed (user keys) map, so AbstractMap's bodies are compiled.
import * from "../../lib/collections/HashMap.mt";
import * from "../../lib/interfaces/Map.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";

class Key {
    public int id;
    constructor(int id) { this.id = id; }
    public function hashCode(): int { return this.id % 4; }
    public function equals(Key other): bool { return this.id == other.id; }
}

string[] words = ["a", "b", "a", "c", "b", "a"];
Map<String, Int> counts = new HashMap<String, Int>();
Map<Key, Int> memo = new HashMap<Key, Int>();
int misses = 0;
int memoSum = 0;
for (int round = 0; round < 3000; round++) {
    String w = new String(words[round % words.length]);
    counts.merge(w, new Int(1), (x, y) -> new Int(x.getValue() + y.getValue()));
    Key k = new Key(round % 10);
    Int cached = memo.getOrDefault(k, new Int(-1));
    if (cached.getValue() < 0) {
        misses = misses + 1;
        cached = new Int(k.id * k.id);
        memo.put(k, cached);
    }
    memoSum = memoSum + cached.getValue();
}
print("a " + counts.get(new String("a")).getValue() + ", b " + counts.get(new String("b")).getValue() + ", c " + counts.get(new String("c")).getValue());
print("memo misses " + misses + ", sum " + memoSum);

// Expected output:
// a 1500, b 1000, c 500
// memo misses 10, sum 85500
