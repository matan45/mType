// MYT-573: AbstractList.equals compares elements in order, whatever the List
// implementation: an ArrayList equals a LinkedList with equal elements in the
// same order. hashCode agrees (the ordered hash from AbstractCollection).
import * from "../../lib/collections/ArrayList.mt";
import * from "../../lib/collections/LinkedList.mt";
import * from "../../lib/collections/HashSet.mt";
import * from "../../lib/interfaces/List.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";

ArrayList<Int> a = new ArrayList<Int>();
LinkedList<Int> b = new LinkedList<Int>();
for (int i = 1; i <= 3; i++) {
    a.add(new Int(i));
    b.add(new Int(i));
}
print("ArrayList equals LinkedList: " + a.equals(b));
print("LinkedList equals ArrayList: " + b.equals(a));
print("hashCodes equal: " + (a.hashCode() == b.hashCode()));

List<Int> la = a;
List<Int> lb = b;
print("via List: " + la.equals(lb));

b.reverse();
print("different order: " + a.equals(b));
b.reverse();
b.add(new Int(4));
print("different size: " + a.equals(b));

HashSet<Int> set = new HashSet<Int>();
set.add(new Int(1));
print("list equals set: " + a.equals(set));
print("equals null-free self: " + a.equals(a));

ArrayList<String> s1 = new ArrayList<String>();
ArrayList<String> s2 = new ArrayList<String>();
s1.add(new String("x"));
s2.add(new String("x"));
print("string lists: " + s1.equals(s2) + " " + (s1.hashCode() == s2.hashCode()));

// Expected output:
// ArrayList equals LinkedList: true
// LinkedList equals ArrayList: true
// hashCodes equal: true
// via List: true
// different order: false
// different size: false
// list equals set: false
// equals null-free self: true
// string lists: true true
