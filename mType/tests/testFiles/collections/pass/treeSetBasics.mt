// MYT-587 AC8: TreeSet keeps its elements sorted and unique (add of an equal
// element returns false), with Int, String and a reversed comparator,
// through the class and a Set<T> receiver; set algebra results are sorted
// TreeSets; a TreeSet equals a HashSet with the same elements.
import * from "../../lib/collections/TreeSet.mt";
import * from "../../lib/collections/HashSet.mt";
import * from "../../lib/interfaces/Set.mt";
import * from "../../lib/functional/Comparators.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";

Set<Int> s = TreeSet::natural<Int>();
int[] input = [5, 3, 9, 3, 1, 5, 7];
for (int x : input) { s.add(x); }
print("sorted unique: " + s.toString() + " add 3 again: " + s.add(3));
s.remove(5);
string line = "";
for (Int x : s) { line = line + x + " "; }
print("after remove 5: " + line + "contains 9 " + s.contains(9));
Set<Int> other = TreeSet::natural<Int>();
other.add(9); other.add(2); other.add(1);
print("union " + s.union(other).toString() + " intersection " + s.intersection(other).toString() + " difference " + s.difference(other).toString());

TreeSet<String> words = new TreeSet<String>(Comparators::reverseOrder<String>());
words.add("pear"); words.add("apple"); words.add("zoo");
print("reversed: " + words.toString() + " first " + words.first() + " last " + words.last());

HashSet<Int> hs = new HashSet<Int>();
hs.add(9); hs.add(7); hs.add(3); hs.add(1);
print("equals HashSet: " + s.equals(hs) + " " + hs.equals(s));

// Expected output:
// sorted unique: [1, 3, 5, 7, 9] add 3 again: false
// after remove 5: 1 3 7 9 contains 9 true
// union [1, 2, 3, 7, 9] intersection [1, 9] difference [3, 7]
// reversed: [zoo, pear, apple] first zoo last apple
// equals HashSet: true true
