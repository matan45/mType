// MYT-745: every key kind the native store holds, and keys it cannot hold.
import * from "../../lib/collections/HashMap.mt";
import * from "../../lib/collections/HashSet.mt";
import * from "../../lib/collections/ArrayList.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/Float.mt";
import * from "../../lib/primitives/Bool.mt";
import * from "../../lib/primitives/String.mt";
value class Point {
    public int x; public int y;
    public constructor(int x, int y) { this.x = x; this.y = y; }
}
function ints(int n): int {
    HashMap<Int, Int> m = new HashMap<Int, Int>();
    for (int i = 0; i < n; i++) { m.put(new Int(i % 97 - 40), new Int(i)); if (i % 5 == 0) { m.remove(new Int(i % 31)); } }
    int t = 0;
    for (Int k : m.getKeys()) { t = t + k.getValue() * 3; }
    return t * 1000 + m.size();
}
function strings(int n): string {
    HashMap<String, Int> m = new HashMap<String, Int>();
    for (int i = 0; i < n; i++) { m.put(new String("key-with-some-length-" + (i % 53)), new Int(i)); if (i % 7 == 0) { m.remove(new String("key-with-some-length-" + (i % 11))); } }
    int hits = 0;
    for (int i = 0; i < 60; i++) { if (m.containsKey(new String("key-with-some-length-" + i))) { hits = hits + 1; } }
    return hits + "/" + m.size();
}
function floats(int n): string {
    HashSet<Float> s = new HashSet<Float>();
    for (int i = 0; i < n; i++) { s.add(new Float((i % 40) * 0.5)); }
    s.add(new Float(0.0)); s.add(new Float(0.0 - 0.0));
    return s.size() + " " + s.contains(new Float(19.5)) + " " + s.contains(new Float(19.25));
}
function bools(int n): int {
    HashMap<Bool, Int> m = new HashMap<Bool, Int>();
    for (int i = 0; i < n; i++) { m.put(new Bool(i % 2 == 0), new Int(i)); }
    return m.size() * 100000 + m.get(new Bool(false)).getValue();
}
function points(int n): string {
    HashMap<Point, Int> m = new HashMap<Point, Int>();
    for (int i = 0; i < n; i++) { m.put(new Point(i % 9, i % 4), new Int(i)); }
    int t = 0;
    for (Point p : m.getKeys()) { t = t + p.x * 10 + p.y; }
    m.remove(new Point(3, 3));
    return m.size() + " " + t + " " + m.containsKey(new Point(3, 3)) + " " + m.containsKey(new Point(8, 0));
}
for (int round = 0; round < 3; round++) {
    print(ints(4000)); print(strings(3000)); print(floats(2000)); print(bools(2001)); print(points(2000));
}
// A key object stays the one that was put, also after a later write to it.
class Cell { public int x; public constructor(int x) { this.x = x; } }
class Far extends Cell { public string name; public constructor(int x, string name) : super(x) { this.name = name; } }
function objects(int n): string {
    HashMap<Cell, Int> m = new HashMap<Cell, Int>();
    Cell first = new Cell(1);
    for (int i = 0; i < n; i++) { m.put(new Cell(i % 20 + 2), new Int(i)); }
    m.put(first, new Int(1));
    m.put(new Far(500, "far"), new Int(2));
    bool same = false; string far = "";
    for (Cell c : m.getKeys()) { if (c == first) { same = true; } if (c isClassOf Far) { far = ((Far) c).name; } }
    return m.size() + " " + same + " " + far + " " + m.containsKey(new Cell(500));
}
function order(): string {
    HashSet<String> s = new HashSet<String>();
    for (int i = 0; i < 9; i++) { s.add(new String("k" + i)); s.add(new String("a longer key than sixteen bytes " + i)); }
    s.remove(new String("k3")); s.remove(new String("a longer key than sixteen bytes 5"));
    string text = "";
    for (String k : s) { text = text + k.getValue() + ","; }
    return text;
}
print(objects(3000));
print(order());
