// A subclass with its own equals() and hashCode() as a key of a map of its
// parent: the script's rules decide, with a user's equality on one side.

import * from "../../lib/primitives/Int.mt";
import * from "../../lib/collections/HashMap.mt";
import * from "../../lib/collections/HashSet.mt";

class Point {
    public int x;
    public int y;
    public constructor(int x, int y) { this.x = x; this.y = y; }
}

// Equal to every Point at the same place, whatever its class.
class Named extends Point {
    public string name;
    public constructor(int x, int y, string name) : super(x, y) { this.name = name; }
    public function equals(Object o): bool {
        return o isClassOf Point && ((Point) o).x == this.x && ((Point) o).y == this.y;
    }
    public function hashCode(): int { return hashCode(new Point(this.x, this.y)); }
}

class Loud extends Point {
    public constructor(int x) : super(x, 0) {}
    public function hashCode(): int { print("hash asked"); return 5; }
}

HashMap<Point, Int> m = new HashMap<Point, Int>();
m.put(new Named(1, 2, "a"), 1);
// The stored key is asked: Named says equal, Point's generated equals does not.
print(m.containsKey(new Point(1, 2)) + " " + m.get(new Point(1, 2)));
print(m.put(new Point(1, 2), 2) + " " + m.size());
print(((Named) m.getKeys()[0]).name);

HashMap<Point, Int> n = new HashMap<Point, Int>();
n.put(new Point(1, 2), 1);
print(n.containsKey(new Named(1, 2, "b")) + " " + n.put(new Named(1, 2, "b"), 2) + " " + n.size());
print(n.remove(new Named(1, 2, "c")) + " " + n.size());

HashSet<Point> s = new HashSet<Point>();
s.add(new Point(3, 0));
print(s.contains(new Loud(3)));
print(s.add(new Loud(3)) + " " + s.add(new Loud(3)) + " " + s.size());
