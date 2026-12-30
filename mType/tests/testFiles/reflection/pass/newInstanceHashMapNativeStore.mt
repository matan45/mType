// MYT-551: a HashMap built through the constructor of a closed mirror
// (HashMap<String, Int>) keeps its type arguments, so it gets the native
// store a `new HashMap<String, Int>()` gets (MYT-570), and works as one.
import * from "../../lib/reflect/Class.mt";
import * from "../../lib/collections/HashMap.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";

Object[] none = new Object[0];
Object made = Class::forName("HashMap<String, Int>").getConstructor(0).newInstance(none);
print("class: " + made.getClass().getName());
HashMap<String, Int> map = (HashMap<String, Int>) made;
map.put(new String("a"), new Int(1));
map.put(new String("b"), new Int(2));
map.put(new String("a"), new Int(3));
print("size: " + map.size());
print("get a: " + map.get(new String("a")));
print("has b: " + map.containsKey(new String("b")));

// Expected output:
// class: HashMap<String,Int>
// size: 2
// get a: 3
// has b: true
