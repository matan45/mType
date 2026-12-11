// MYT-585 AC4: a LinkedHashMap equals a HashMap with the same mappings (in
// both directions, whatever the order) and hashes alike; the same holds for
// LinkedHashSet and HashSet. A different value or element breaks equality.
import * from "../../lib/collections/LinkedHashMap.mt";
import * from "../../lib/collections/LinkedHashSet.mt";
import * from "../../lib/collections/HashMap.mt";
import * from "../../lib/collections/HashSet.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";

LinkedHashMap<String, Int> lm = new LinkedHashMap<String, Int>();
HashMap<String, Int> hm = new HashMap<String, Int>();
lm.put("x", 1); lm.put("y", 2); lm.put("z", 3);
hm.put("z", 3); hm.put("x", 1); hm.put("y", 2);
print("maps equal: " + lm.equals(hm) + " " + hm.equals(lm) + ", hash alike: " + (lm.hashCode() == hm.hashCode()));
hm.put("y", 20);
print("after change: " + lm.equals(hm));

LinkedHashSet<Int> ls = new LinkedHashSet<Int>();
HashSet<Int> hs = new HashSet<Int>();
ls.add(3); ls.add(1); ls.add(2);
hs.add(1); hs.add(2); hs.add(3);
print("sets equal: " + ls.equals(hs) + " " + hs.equals(ls) + ", hash alike: " + (ls.hashCode() == hs.hashCode()));
hs.add(4);
print("after add: " + ls.equals(hs));

// Expected output:
// maps equal: true true, hash alike: true
// after change: false
// sets equal: true true, hash alike: true
// after add: false
