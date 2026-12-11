// MYT-585 AC5: three keys whose hashes collide; removing the middle one must
// not lose the third (the open-addressing index backward-shifts the chain),
// and the order of the survivors is unchanged.
import * from "../../lib/collections/LinkedHashMap.mt";
import * from "../../lib/primitives/Int.mt";

class SameHash {
    int id;
    constructor(int id) { this.id = id; }
    public function hashCode(): int { return 7; }
    public function equals(SameHash other): bool { return this.id == other.id; }
    public function toString(): string { return "k" + this.id; }
}

LinkedHashMap<SameHash, Int> m = new LinkedHashMap<SameHash, Int>();
m.put(new SameHash(1), 100);
m.put(new SameHash(2), 200);
m.put(new SameHash(3), 300);
print("removed middle: " + m.remove(new SameHash(2)));
print("third still found: " + m.get(new SameHash(3)) + " containsKey: " + m.containsKey(new SameHash(3)));
print("middle gone: " + m.containsKey(new SameHash(2)) + ", order: " + m.toString());

// Expected output:
// removed middle: true
// third still found: 300 containsKey: true
// middle gone: false, order: {k1=100, k3=300}
