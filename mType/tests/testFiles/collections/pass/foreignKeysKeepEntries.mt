// A HashMap / HashSet of a small int-only class keeps its entries in a native
// store, which holds only keys of exactly that class. A key of a subclass was
// dropped without an error: put() returned null and size() stayed the same.
// `Key` runs on the store until the first `SubKey` arrives; `Twin` has the
// same hash codes and equality written by hand, so its collections run
// HashMap.mt / HashSet.mt from the start and are the reference.

import * from "../../lib/primitives/Int.mt";
import * from "../../lib/collections/HashMap.mt";
import * from "../../lib/collections/HashSet.mt";
import * from "../../lib/collections/LinkedHashMap.mt";
import * from "../../lib/collections/LinkedHashSet.mt";
import * from "../../lib/interfaces/MapEntry.mt";
import * from "../../lib/interfaces/Map.mt";
import * from "../../lib/interfaces/Set.mt";
import * from "../../lib/Iterator.mt";
import * from "../../lib/exceptions/IllegalArgumentException.mt";

class Key {
    public int n;
    public constructor(int n) { this.n = n; }
    public function toString(): string { return "k" + this.n; }
}
class SubKey extends Key {
    public constructor(int n) : super(n) {}
    public function toString(): string { return "s" + this.n; }
}

class Twin {
    public int n;
    public bool sub;
    public constructor(int n, bool sub) { this.n = n; this.sub = sub; }
    public function equals(Object o): bool {
        return o isClassOf Twin && ((Twin) o).n == this.n && ((Twin) o).sub == this.sub;
    }
    public function hashCode(): int { return 31 + this.n; }
    public function toString(): string {
        if (this.sub) { return "s" + this.n; }
        return "k" + this.n;
    }
}

function key(int n, bool sub): Key {
    if (sub) { return new SubKey(n); }
    return new Key(n);
}

function render(HashMap<Key, Int> m): string {
    string out = m.size() + ":";
    for (Key k : m) { out = out + " " + k; }
    return out + " " + m;
}
function renderTwin(HashMap<Twin, Int> m): string {
    string out = m.size() + ":";
    for (Twin k : m) { out = out + " " + k; }
    return out + " " + m;
}

// The same calls on both maps, comparing every answer. The first subclass key
// comes at step `foreignAt`, before and after resizes.
function sameAnswers(int capacity, int foreignAt, int steps): bool {
    HashMap<Key, Int> a = new HashMap<Key, Int>(capacity);
    HashMap<Twin, Int> b = new HashMap<Twin, Int>(capacity);
    HashSet<Key> s = new HashSet<Key>(capacity);
    HashSet<Twin> t = new HashSet<Twin>(capacity);
    bool same = true;
    for (int i = 0; i < steps; i++) {
        bool sub = i >= foreignAt && i % 3 == 0;
        int n = (i * 7) % 23;
        Int? oldA = a.put(key(n, sub), new Int(i));
        Int? oldB = b.put(new Twin(n, sub), new Int(i));
        same = same && (oldA + "") == (oldB + "");
        same = same && s.add(key(n, sub)) == t.add(new Twin(n, sub));
        if (i % 5 == 4) {
            same = same && a.remove(key(n, !sub)) == b.remove(new Twin(n, !sub));
            same = same && s.remove(key(n, sub)) == t.remove(new Twin(n, sub));
        }
        same = same && a.containsKey(key(n, true)) == b.containsKey(new Twin(n, true));
        same = same && s.contains(key(n, false)) == t.contains(new Twin(n, false));
        same = same && (a.get(key(n, false)) + "") == (b.get(new Twin(n, false)) + "");
    }
    return same && render(a) == renderTwin(b) && s.toString() == t.toString() &&
           a.hashCode() == b.hashCode();
}

int runs = 0;
int different = 0;
int[] capacities = [0, 4, 8, 32];
for (int capacity : capacities) {
    for (int foreignAt = 0; foreignAt < 40; foreignAt++) {
        runs = runs + 1;
        if (!sameAnswers(capacity, foreignAt, 40)) { different = different + 1; }
    }
}
print("runs: " + runs + ", different from HashMap.mt: " + different);

HashMap<Key, Int> m = new HashMap<Key, Int>();
m.put(new Key(1), 10);
m.put(new Key(2), 20);
print("before: " + m);

// Iterators work on a snapshot; the change of the store is not visible to them.
Iterator<Key> active = m.iterator();
Iterator<MapEntry<Key, Int>> entries = m.entryIterator();
print("first: " + active.next() + " " + entries.next().getValue());
print("put: " + m.put(new SubKey(1), 11));
print("rest: " + active.next() + " " + active.hasNext() + " " + entries.next().getValue());
print("after: " + render(m));
print("get: " + m.get(new Key(1)) + " " + m.get(new SubKey(1)) + " " + m.get(new SubKey(2)));
print("update: " + m.put(new SubKey(1), 12) + " " + m.get(new SubKey(1)) + " " + m.size());

for (int i = 3; i < 60; i++) { m.put(key(i, i % 2 == 0), i); }
print("grown: " + m.size() + " " + m.get(new SubKey(58)) + " " + m.get(new Key(59)) + " " + m.get(new Key(58)));

print("remove: " + m.remove(new SubKey(1)) + " " + m.remove(new SubKey(1)) + " " + m.containsKey(new Key(1)));
Map<Key, Int> asMap = m;
class Unset { public Key key; }
try { asMap.put(new Unset().key, 1); } catch (IllegalArgumentException e) { print("null: " + e.getMessage()); }
m.clear();
print("cleared: " + m.size() + " " + m + " " + m.isEmpty());
m.put(new Key(7), 70);
m.put(new SubKey(7), 71);
print("reused: " + render(m));

// putAll in both directions, equality and hash across the two layouts.
HashMap<Key, Int> plain = new HashMap<Key, Int>();
plain.put(new Key(7), 70);
print("equal: " + plain.equals(m) + " " + m.equals(plain));
plain.putAll(m);
print("putAll: " + render(plain) + " " + plain.equals(m) + " " + m.equals(plain) + " " +
      (plain.hashCode() == m.hashCode()));
HashMap<Key, Int> copy = new HashMap<Key, Int>();
copy.put(new SubKey(8), 80);
copy.putAll(plain);
print("copy: " + copy.size() + " " + copy.get(new SubKey(7)) + " " + copy.containsValue(new Int(80)));

HashSet<Key> set = new HashSet<Key>();
print("add: " + set.add(new Key(1)) + " " + set.add(new SubKey(1)) + " " + set.add(new SubKey(1)) + " " + set.size());
HashSet<Key> other = new HashSet<Key>();
other.add(new SubKey(1));
print("algebra: " + set.union(other) + " " + set.intersection(other) + " " + set.difference(other) + " " +
      other.isSubsetOf(set));

// Only asked for: nothing is lost, and the answer is the script's.
HashSet<Key> asked = new HashSet<Key>();
asked.add(new Key(3));
print("asked: " + asked.contains(new SubKey(3)) + " " + asked.remove(new SubKey(3)) + " " + asked);

LinkedHashMap<Key, Int> linked = new LinkedHashMap<Key, Int>();
linked.put(new SubKey(5), 1);
linked.put(new Key(5), 2);
linked.put(new SubKey(5), 3);
print("linked: " + linked);
LinkedHashSet<Key> linkedSet = new LinkedHashSet<Key>();
linkedSet.add(new Key(5));
print("linked set: " + linkedSet.add(new SubKey(5)) + " " + linkedSet.add(new SubKey(5)) + " " + linkedSet);

// Through the interfaces.
Map<Key, Int> viaMap = new HashMap<Key, Int>();
viaMap.put(new SubKey(1), 1);
Set<Key> viaSet = new HashSet<Key>();
viaSet.add(new SubKey(1));
print("interfaces: " + viaMap + " " + viaSet);
