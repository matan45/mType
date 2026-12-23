// MYT-726: keys that differ only in an inherited field are different keys; the
// second put used to replace the first value.
import * from "../../lib/collections/HashMap.mt";
import * from "../../lib/collections/HashSet.mt";
import * from "../../lib/collections/ArrayList.mt";
import * from "../../lib/primitives/Int.mt";

class Id {
    public string id;
    public constructor(string id) { this.id = id; }
}
class Key extends Id {
    public string kind;
    public constructor(string id, string kind): super(id) { this.kind = kind; }
}
class Point {
    public int x;
    public constructor(int x) { this.x = x; }
}
class Text extends Point {
    public string text;
    public constructor(int x, string text): super(x) { this.text = text; }
}

HashMap<Key, Int> map = new HashMap<Key, Int>();
map.put(new Key("a", "k"), 1);
map.put(new Key("b", "k"), 2);
map.put(new Key("a", "k"), 3);
print(map.size() + " " + map.get(new Key("a", "k")) + " " + map.get(new Key("b", "k")) + " " + map.containsKey(new Key("c", "k")));
map.remove(new Key("a", "k"));
print(map.size() + " " + map.containsKey(new Key("a", "k")) + " " + map.get(new Key("b", "k")));

HashSet<Text> set = new HashSet<Text>();
set.add(new Text(1, "a"));
set.add(new Text(1, "b"));
set.add(new Text(1, "a"));
print(set.size() + " " + set.contains(new Text(1, "b")) + " " + set.contains(new Text(1, "c")));

ArrayList<Key> list = new ArrayList<Key>();
list.add(new Key("a", "k"));
list.add(new Key("b", "k"));
print(list.indexOf(new Key("b", "k")) + " " + list.contains(new Key("c", "k")));
