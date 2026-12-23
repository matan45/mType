// A map hands out the key objects that were put in, whether a native store or
// HashMap.mt holds the entries. The store handed out copies: they were not the
// same object, and a write through one was lost.

import * from "../../lib/primitives/Int.mt";
import * from "../../lib/collections/HashMap.mt";
import * from "../../lib/collections/HashSet.mt";

class Key { public int n; public constructor(int n) { this.n = n; } }
class Twin {
    public int n;
    public constructor(int n) { this.n = n; }
    public function equals(Object o): bool { return o isClassOf Twin && ((Twin) o).n == this.n; }
    public function hashCode(): int { return 31 + this.n; }
}

Key k = new Key(1);
Twin t = new Twin(1);
HashMap<Key, Int> ks = new HashMap<Key, Int>();
HashMap<Twin, Int> ts = new HashMap<Twin, Int>();
ks.put(k, 1);
ts.put(t, 1);
print("same object: " + (ks.getKeys()[0] == k) + " " + (ts.getKeys()[0] == t));
// An update keeps the first key object.
ks.put(new Key(1), 2);
ts.put(new Twin(1), 2);
print("after an update: " + (ks.getKeys()[0] == k) + " " + (ts.getKeys()[0] == t));
for (Key each : ks) { each.n = 5; }
for (Twin each : ts) { each.n = 5; }
print("written: " + k.n + " " + t.n);
// A key changed while it is in the map is found under neither value.
print("old value: " + ks.containsKey(new Key(1)) + " " + ts.containsKey(new Twin(1)));
print("new value: " + ks.containsKey(new Key(5)) + " " + ts.containsKey(new Twin(5)));
ks.put(new Key(1), 3);
ts.put(new Twin(1), 3);
print("put again: " + ks.size() + " " + ts.size());

HashSet<Key> set = new HashSet<Key>();
Key inSet = new Key(9);
set.add(inSet);
print("set: " + (set.toArray()[0] == inSet));

function filled(): HashMap<Key, Int> {
    HashMap<Key, Int> m = new HashMap<Key, Int>();
    for (int i = 0; i < 5000; i++) { m.put(new Key(i), new Int(i)); }
    return m;
}
int sum = 0;
for (Key each : filled()) { sum = sum + each.n; }
print("keys live as long as the map: " + sum);
