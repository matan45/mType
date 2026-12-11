// MYT-614 (item 5): HashMap.hashCode() on maps the runtime keeps in its native
// store (Int and String keys). The body used to loop over the script `keys`
// and `values` arrays, which the store leaves empty, so every such map hashed
// to 0. It now reads through getKeys() / getValues(), which the store answers.
import * from "../../lib/collections/HashMap.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";

function intMap(int k1, int v1, int k2, int v2): HashMap<Int, Int> {
    HashMap<Int, Int> m = new HashMap<Int, Int>();
    m.put(new Int(k1), new Int(v1));
    m.put(new Int(k2), new Int(v2));
    return m;
}

function stringMap(string k1, int v1, string k2, int v2): HashMap<String, Int> {
    HashMap<String, Int> m = new HashMap<String, Int>();
    m.put(new String(k1), new Int(v1));
    m.put(new String(k2), new Int(v2));
    return m;
}

function emptyIntMap(): HashMap<Int, Int> {
    return new HashMap<Int, Int>();
}

function main(): void {
    HashMap<Int, Int> a = intMap(1, 10, 2, 20);
    print("same entries, other insertion order: " + (a.hashCode() == intMap(2, 20, 1, 10).hashCode()));
    print("different value: " + (a.hashCode() != intMap(1, 10, 2, 21).hashCode()));
    print("different key: " + (a.hashCode() != intMap(1, 10, 3, 20).hashCode()));
    print("non-empty is not zero: " + (a.hashCode() != 0));
    print("empty: " + emptyIntMap().hashCode());

    HashMap<Int, Int> b = intMap(1, 10, 9, 90);
    b.remove(new Int(9));
    b.put(new Int(2), new Int(20));
    print("after remove and put: " + (a.hashCode() == b.hashCode()));

    b.put(new Int(2), new Int(99));
    print("after overwriting a value: " + (a.hashCode() != b.hashCode()));

    print("string keys, same entries: " + (stringMap("x", 1, "y", 2).hashCode() == stringMap("y", 2, "x", 1).hashCode()));
    print("string keys, different entries: " + (stringMap("x", 1, "y", 2).hashCode() != stringMap("x", 1, "z", 2).hashCode()));
}
main();

// Expected output:
// same entries, other insertion order: true
// different value: true
// different key: true
// non-empty is not zero: true
// empty: 0
// after remove and put: true
// after overwriting a value: true
// string keys, same entries: true
// string keys, different entries: true
