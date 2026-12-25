// A cast keeps null. The field access behind it is a NullPointerException, as
// a method call is; it was an error no catch saw. The null comes from a field
// that nothing has set: a cast does not drop the `?` of a nullable value (MYT-735).
import * from "../../lib/exceptions/Exception.mt";
import * from "../../lib/primitives/Int.mt";

class Leaf {
    public int size;
    public Leaf next;
    constructor(int size) { this.size = size; }
    public function grow(): int { this.size = this.size + 1; return this.size; }
}
value class Point {
    public int x;
    constructor(int x) { this.x = x; }
}

class Cell { public Object value; }

function cell(Object? maybe): Cell {
    Cell cell = new Cell();
    if (maybe != null) { cell.value = maybe; }
    return cell;
}

function read(Leaf? maybe): string {
    try { Leaf leaf = (Leaf) cell(maybe).value; return "" + leaf.size; }
    catch (Exception e) { return e.getMessage(); }
}
function readChain(Leaf? maybe): string {
    try { return "" + ((Leaf) ((Leaf) cell(maybe).value).next).size; }
    catch (Exception e) { return e.getMessage(); }
}
function store(Leaf? maybe): string {
    try { Leaf leaf = (Leaf) cell(maybe).value; leaf.size = 5; return "" + leaf.size; }
    catch (Exception e) { return e.getMessage(); }
}
function add(Leaf? maybe): string {
    try { Leaf leaf = (Leaf) cell(maybe).value; leaf.size += 5; return "" + leaf.size; }
    catch (Exception e) { return e.getMessage(); }
}
function call(Leaf? maybe): string {
    try { Leaf leaf = (Leaf) cell(maybe).value; return "" + leaf.grow(); }
    catch (Exception e) { return e.getMessage(); }
}
function point(Point? maybe): string {
    try { Point p = (Point) cell(maybe).value; return "" + p.x; }
    catch (Exception e) { return e.getMessage(); }
}

print(read(new Leaf(1)) + " / " + read(null));
print(readChain(new Leaf(1)));
print(store(new Leaf(1)) + " / " + store(null));
print(add(new Leaf(1)) + " / " + add(null));
print(call(new Leaf(1)) + " / " + call(null));
print(point(new Point(1)) + " / " + point(null));

int nulls = 0;
Cell none = new Cell();
for (int i = 0; i < 2000; i++) {
    try { Leaf leaf = (Leaf) none.value; nulls = nulls + leaf.size; }
    catch (Exception e) { nulls = nulls + 1; }
}
print(nulls);
