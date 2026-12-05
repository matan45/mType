// MYT-575: forEachEntry(BiConsumer<K, V>) visits every entry once, on
// native-store and script-backed maps, through a Map-typed receiver.
import * from "../../lib/collections/HashMap.mt";
import * from "../../lib/interfaces/Map.mt";
import * from "../../lib/functional/BiConsumer.mt";
import * from "../../lib/primitives/Int.mt";

class Key {
    public int id;
    constructor(int id) { this.id = id; }
    public function hashCode(): int { return this.id; }
    public function equals(Key other): bool { return this.id == other.id; }
}

Map<Int, Int> m = new HashMap<Int, Int>();
for (int i = 1; i <= 5; i++) {
    m.put(new Int(i), new Int(i * i));
}
int keySum = 0;
int valueSum = 0;
int visits = 0;
m.forEachEntry((k, v) -> {
    keySum = keySum + k.getValue();
    valueSum = valueSum + v.getValue();
    visits = visits + 1;
});
print("Int keys: visits " + visits + ", key sum " + keySum + ", value sum " + valueSum);

HashMap<Key, Int> u = new HashMap<Key, Int>();
u.put(new Key(2), new Int(20));
u.put(new Key(3), new Int(30));
int product = 1;
BiConsumer<Key, Int> mul = (k, v) -> { product = product * (k.id + v.getValue()); };
u.forEachEntry(mul);
print("user keys: product " + product);

// Expected output:
// Int keys: visits 5, key sum 15, value sum 55
// user keys: product 726
