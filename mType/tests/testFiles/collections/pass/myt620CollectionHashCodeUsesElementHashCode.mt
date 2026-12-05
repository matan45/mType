// MYT-620 (item 8) / MYT-621 (item 6): the native hashCode(x), which every
// collection's hashCode() calls on its elements, runs the element's own
// hashCode() when its class declares one. It hashed every object by its
// fields, so two lists equal by their elements' equals() had different hash
// codes whenever equals() ignored a field.
// `Tagged` is equal by id; the label is ignored by equals() and hashCode().

import * from "../../lib/primitives/Int.mt";
import * from "../../lib/collections/ArrayList.mt";
import * from "../../lib/collections/LinkedList.mt";
import * from "../../lib/collections/HashSet.mt";
import * from "../../lib/collections/HashMap.mt";

class Tagged {
    public int id;
    public string label;
    public constructor(int id, string label) { this.id = id; this.label = label; }
    public function equals(Object other): bool {
        if (other isClassOf Tagged) {
            Tagged that = (Tagged) other;
            return that.id == this.id;
        }
        return false;
    }
    public function hashCode(): int { return this.id * 7; }
}

// No hashCode() of its own: hashed by its fields, as before.
class Plain {
    public int id;
    public string label;
    public constructor(int id, string label) { this.id = id; this.label = label; }
}

Tagged a = new Tagged(1, "first");
Tagged b = new Tagged(1, "second");
print("elements: " + a.equals(b) + " " + (a.hashCode() == b.hashCode()));
print("native hashCode: " + (hashCode(a) == hashCode(b)) + " " + (hashCode(a) == a.hashCode()));

ArrayList<Tagged> listA = new ArrayList<Tagged>();
listA.add(a);
ArrayList<Tagged> listB = new ArrayList<Tagged>();
listB.add(b);
print("ArrayList: " + listA.equals(listB) + " " + (listA.hashCode() == listB.hashCode()));

LinkedList<Tagged> linkedA = new LinkedList<Tagged>();
linkedA.add(a);
LinkedList<Tagged> linkedB = new LinkedList<Tagged>();
linkedB.add(b);
print("LinkedList: " + (linkedA.hashCode() == linkedB.hashCode()));

HashSet<Tagged> setA = new HashSet<Tagged>();
setA.add(a);
HashSet<Tagged> setB = new HashSet<Tagged>();
setB.add(b);
print("HashSet: " + (setA.hashCode() == setB.hashCode()));

HashMap<Tagged, Int> mapA = new HashMap<Tagged, Int>();
mapA.put(a, new Int(1));
HashMap<Tagged, Int> mapB = new HashMap<Tagged, Int>();
mapB.put(b, new Int(1));
print("HashMap: " + (mapA.hashCode() == mapB.hashCode()));

print("no own hashCode: " + (hashCode(new Plain(1, "x")) == hashCode(new Plain(1, "x"))) + " " +
      (hashCode(new Plain(1, "x")) == hashCode(new Plain(1, "y"))));

// Often enough to compile the loop: both tiers call the declared method.
int drift = 0;
for (int i = 0; i < 3000; i++) {
    drift = drift + hashCode(a) - a.hashCode() + listA.hashCode() - listB.hashCode();
}
print("hot loop drift: " + drift);

// Expected output:
// elements: true true
// native hashCode: true true
// ArrayList: true true
// LinkedList: true
// HashSet: true
// HashMap: true
// no own hashCode: true false
// hot loop drift: 0
