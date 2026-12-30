// Reflection on a HashMap / HashSet with a native store: a method called with a
// subclass key keeps the entry, and the fields show the entries.

import * from "../../lib/primitives/Int.mt";
import * from "../../lib/collections/HashMap.mt";
import * from "../../lib/collections/HashSet.mt";
import * from "../../lib/reflect/Class.mt";

class Key { public int n; public constructor(int n) { this.n = n; } }
class SubKey extends Key { public constructor(int n) : super(n) {} }

HashMap<Key, Int> m = new HashMap<Key, Int>();
m.put(new Key(1), 1);
Class mapClass = m.getClass();
Object[] args = new Object[2];
args[0] = new SubKey(1);
args[1] = new Int(2);
mapClass.getMethod("put", 2).invoke(m, args);
print("invoked: " + m.size() + " " + m.get(new SubKey(1)) + " " + m.get(new Key(1)));

HashMap<Int, Int> ints = new HashMap<Int, Int>();
ints.put(1, 10);
ints.put(2, 20);
Field count = ints.getClass().getDeclaredField("count");
count.setAccessible(true);
print("count: " + count.get(ints) + " " + ints.size());
Field capacity = ints.getClass().getDeclaredField("capacity");
capacity.setAccessible(true);
print("capacity: " + capacity.get(ints));
ints.put(3, 30);
print("still a map: " + ints + " " + count.get(ints));

HashSet<Key> s = new HashSet<Key>();
s.add(new Key(4));
Field size = s.getClass().getDeclaredField("count");
size.setAccessible(true);
print("set: " + size.get(s) + " " + s.contains(new Key(4)));
