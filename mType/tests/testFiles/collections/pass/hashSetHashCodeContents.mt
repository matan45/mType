// MYT-614 (item 5): HashSet.hashCode() on sets the runtime keeps in its native
// store (Int and String elements). The body used to loop over the script
// `elements` array, which the store leaves empty, so every such set hashed to
// 0. It now reads through toArray(), which the store answers.
import * from "../../lib/collections/HashSet.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";

function intSet(int a, int b, int c): HashSet<Int> {
    HashSet<Int> s = new HashSet<Int>();
    s.add(new Int(a));
    s.add(new Int(b));
    s.add(new Int(c));
    return s;
}

function stringSet(string a, string b): HashSet<String> {
    HashSet<String> s = new HashSet<String>();
    s.add(new String(a));
    s.add(new String(b));
    return s;
}

function emptyIntSet(): HashSet<Int> {
    return new HashSet<Int>();
}

function main(): void {
    HashSet<Int> abc = intSet(1, 2, 3);
    HashSet<Int> cba = intSet(3, 2, 1);
    HashSet<Int> abd = intSet(1, 2, 4);
    print("same elements, other insertion order: " + (abc.hashCode() == cba.hashCode()));
    print("different elements: " + (abc.hashCode() != abd.hashCode()));
    print("non-empty is not zero: " + (abc.hashCode() != 0));
    print("empty: " + emptyIntSet().hashCode());

    abd.remove(new Int(4));
    abd.add(new Int(3));
    print("after remove and add: " + (abc.hashCode() == abd.hashCode()));

    cba.clear();
    print("after clear: " + cba.hashCode());

    print("strings, same elements: " + (stringSet("x", "y").hashCode() == stringSet("y", "x").hashCode()));
    print("strings, different elements: " + (stringSet("x", "y").hashCode() != stringSet("x", "z").hashCode()));
}
main();

// Expected output:
// same elements, other insertion order: true
// different elements: true
// non-empty is not zero: true
// empty: 0
// after remove and add: true
// after clear: 0
// strings, same elements: true
// strings, different elements: true
