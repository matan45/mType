// MYT-621 (items 2 and 3): a HashMap backed by the native store (Int keys)
// iterates in the order HashMap.mt gives for the same hash codes, whatever the
// constructor argument and however the puts and updates interleave.
// The store grew before it looked the key up, so an update at 3/4 full resized
// it (HashMap.mt grows after inserting a new key), and a capacity argument of
// 0 or less gave 32 slots (HashMap.mt gives 4): 27 of the 468 runs below
// iterated in another order.
// `IntKey` has the hash codes of the Int it wraps and a hand-written
// equals/hashCode, so its maps run HashMap.mt.
// Float keys: -0.0 and 0.0 are two keys in both implementations.

import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/Float.mt";
import * from "../../lib/collections/HashMap.mt";

class IntKey {
    public int v;
    public constructor(int v) { this.v = v; }
    public function equals(IntKey other): bool { return this.v == other.v; }
    public function hashCode(): int { return hashCode(this.v); }
}

function nativeOrder(HashMap<Int, Int> m): string {
    string out = "";
    for (Int k : m) { out = out + k.getValue() + " "; }
    return out;
}

function scriptOrder(HashMap<IntKey, Int> m): string {
    string out = "";
    for (IntKey k : m) { out = out + k.v + " "; }
    return out;
}

// `count` keys `step` apart, with two updates of an existing key after each
// insert (so some land exactly at 3/4 full).
function sameOrder(int capacity, int count, int step): bool {
    HashMap<Int, Int> a = new HashMap<Int, Int>(capacity);
    HashMap<IntKey, Int> b = new HashMap<IntKey, Int>(capacity);
    for (int i = 0; i < count; i++) {
        a.put(new Int(i * step), new Int(i));
        b.put(new IntKey(i * step), new Int(i));
        for (int u = 0; u < 2; u++) {
            a.put(new Int(0), new Int(u));
            b.put(new IntKey(0), new Int(u));
        }
    }
    return nativeOrder(a) == scriptOrder(b);
}

int runs = 0;
int mismatches = 0;
int[] capacities = [0, 1, 4, 5, 8, 32];
int[] steps = [1, 3, 7, 16, 17, 33];
for (int capacity : capacities) {
    for (int step : steps) {
        for (int count = 1; count < 40; count = count + 3) {
            runs = runs + 1;
            if (!sameOrder(capacity, count, step)) { mismatches = mismatches + 1; }
        }
    }
}
print("runs: " + runs + ", order mismatches: " + mismatches);

HashMap<Float, Int> zeros = new HashMap<Float, Int>(4);
zeros.put(new Float(0.0), new Int(1));
zeros.put(new Float(-0.0), new Int(2));
print("float zeros: " + zeros.size() + " " + zeros.get(new Float(0.0)).getValue() + " " +
      zeros.get(new Float(-0.0)).getValue());

// Expected output:
// runs: 468, order mismatches: 0
// float zeros: 2 1 2
