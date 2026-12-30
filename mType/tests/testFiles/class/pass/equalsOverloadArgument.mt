// `equals(Point other)` stands beside Object's equals: called through Object or
// a type parameter, it runs for a Point only. It ran for any argument and read
// that object's fields as a Point's.
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";
import * from "../../lib/collections/HashMap.mt";
import * from "../../lib/collections/HashSet.mt";

class Point {
    public int x;
    public int y;
    public constructor(int x, int y) { this.x = x; this.y = y; }
    public function equals(Point other): bool { return this.x == other.x && this.y == other.y; }
    public function hashCode(): int { return 7; }
}
class Point3 extends Point {
    public constructor(int x, int y) : super(x, y) { }
}
class One {
    public int value;
    public constructor(int value) { this.value = value; }
    public function hashCode(): int { return new Int(this.value).hashCode(); }
}
class Crate<T> {
    public T item;
    public constructor(T item) { this.item = item; }
    public function holds(Object other): bool { return this.item.equals(other); }
}

function show(string name, Crate<Point> crate, Object other, int n): void {
    int hits = 0;
    for (int i = 0; i < n; i++) { if (crate.holds(other)) { hits++; } }
    print(name + " " + hits);
}

Crate<Point> crate = new Crate<Point>(new Point(1, 2));
for (int round = 0; round < 2; round++) {
    int n = 3 + round * 2000;
    show("point", crate, new Point(1, 2), n);
    show("subclass", crate, new Point3(1, 2), n);
    show("other point", crate, new Point(1, 3), n);
    show("fewer fields", crate, new One(1), n);
    show("string", crate, new String("p"), n);
    show("array", crate, new int[1], n);
}

function boxes(int n): string {
    Crate<Int> number = new Crate<Int>(new Int(3));
    Crate<String> text = new Crate<String>(new String("3"));
    Object one = new One(3);
    Object three = new Int(3);
    Object word = new String("3");
    string hits = "";
    int same = 0;
    int mixed = 0;
    for (int i = 0; i < n; i++) {
        if (number.holds(three) && text.holds(word)) { same++; }
        if (number.holds(one) || number.holds(word) || text.holds(three) || text.holds(one)) { mixed++; }
    }
    return same + " " + mixed;
}
print(boxes(2));
print(boxes(2000));

Object point = new Point(1, 2);
print(point.equals(new Point(1, 2)) + " " + point.equals(new One(1)) + " " + point.equals(new String("p")));

HashMap<Object, Int> map = new HashMap<Object, Int>();
map.put(new Int(3), new Int(30));
map.put(new One(3), new Int(31));
print(map.size() + " " + map.get(new Int(3)).getValue() + " " + map.get(new One(3)).getValue());
HashSet<Point> set = new HashSet<Point>();
for (int i = 0; i < 1000; i++) { set.add(new Point(i % 3, 0)); }
print(set.size());
