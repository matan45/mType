// MYT-614 (items 2, 4, 5): hashCode() of a collection filled and read through
// an interface-typed receiver equals that of the same contents built through
// the class. It used to differ twice over: List<Int>.add(3) stored a raw int
// (add is declared on Collection, so the argument was not boxed), and
// hashCode() on Set / Map receivers ran against the native store's empty
// script arrays.
import * from "../../lib/collections/ArrayList.mt";
import * from "../../lib/collections/HashSet.mt";
import * from "../../lib/collections/HashMap.mt";
import * from "../../lib/interfaces/List.mt";
import * from "../../lib/interfaces/Set.mt";
import * from "../../lib/interfaces/Map.mt";
import * from "../../lib/Collection.mt";
import * from "../../lib/primitives/Int.mt";

function viaList(): List<Int> {
    List<Int> xs = new ArrayList<Int>();
    xs.add(1);
    xs.add(2);
    return xs;
}

function viaArrayList(): ArrayList<Int> {
    ArrayList<Int> xs = new ArrayList<Int>();
    xs.add(1);
    xs.add(2);
    return xs;
}

function viaSet(): Set<Int> {
    Set<Int> s = new HashSet<Int>();
    s.add(1);
    s.add(2);
    return s;
}

function viaHashSet(): HashSet<Int> {
    HashSet<Int> s = new HashSet<Int>();
    s.add(2);
    s.add(1);
    return s;
}

function viaMap(): Map<Int, Int> {
    Map<Int, Int> m = new HashMap<Int, Int>();
    m.put(1, 10);
    m.put(2, 20);
    return m;
}

function viaHashMap(): HashMap<Int, Int> {
    HashMap<Int, Int> m = new HashMap<Int, Int>();
    m.put(2, 20);
    m.put(1, 10);
    return m;
}

function hashOfCollection(Collection<Int> c): int {
    return c.hashCode();
}

function main(): void {
    print("List vs ArrayList: " + (viaList().hashCode() == viaArrayList().hashCode()));
    print("Set vs HashSet: " + (viaSet().hashCode() == viaHashSet().hashCode()));
    print("Map vs HashMap: " + (viaMap().hashCode() == viaHashMap().hashCode()));
    print("as a Collection parameter: " + (hashOfCollection(viaList()) == viaArrayList().hashCode()));
    print("Set is not zero: " + (viaSet().hashCode() != 0));
    print("Map is not zero: " + (viaMap().hashCode() != 0));
}
main();

// Expected output:
// List vs ArrayList: true
// Set vs HashSet: true
// Map vs HashMap: true
// as a Collection parameter: true
// Set is not zero: true
// Map is not zero: true
