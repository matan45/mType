// MYT-614 (item 5), hot variant: hashCode() of a native-store HashSet and
// HashMap called often enough to be compiled. hashCode() reads the store
// through this.toArray() / this.getKeys() / this.getValues(); those
// self-calls must still reach the store once the method is compiled. Every
// map and set in this file is store-backed (see hashCodeMixedMapKindsJitCanary.mt
// for the mixed case, MYT-617).
import * from "../../lib/collections/HashSet.mt";
import * from "../../lib/collections/HashMap.mt";
import * from "../../lib/primitives/Int.mt";

function hashOfSet(HashSet<Int> s): int {
    return s.hashCode();
}

function hashOfMap(HashMap<Int, Int> m): int {
    return m.hashCode();
}

function main(): void {
    HashSet<Int> s = new HashSet<Int>();
    HashMap<Int, Int> m = new HashMap<Int, Int>();
    for (int i = 0; i < 40; i = i + 1) {
        s.add(new Int(i));
        m.put(new Int(i), new Int(i * 3));
    }

    int setHash = hashOfSet(s);
    int mapHash = hashOfMap(m);
    int setStable = 0;
    int mapStable = 0;
    for (int r = 0; r < 400; r = r + 1) {
        if (hashOfSet(s) == setHash) {
            setStable = setStable + 1;
        }
        if (hashOfMap(m) == mapHash) {
            mapStable = mapStable + 1;
        }
    }
    print("set hash is not zero: " + (setHash != 0));
    print("map hash is not zero: " + (mapHash != 0));
    print("set hash stable: " + setStable);
    print("map hash stable: " + mapStable);

    s.add(new Int(1000));
    m.put(new Int(1000), new Int(1));
    print("set hash follows a change: " + (hashOfSet(s) != setHash));
    print("map hash follows a change: " + (hashOfMap(m) != mapHash));
}
main();

// Expected output:
// set hash is not zero: true
// map hash is not zero: true
// set hash stable: 400
// map hash stable: 400
// set hash follows a change: true
// map hash follows a change: true
