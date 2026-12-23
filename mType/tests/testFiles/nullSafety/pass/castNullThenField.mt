// A cast keeps null. The field access behind it is a NullPointerException, as
// a method call is; it was an error no catch saw. The null comes from an unset
// array element: a cast does not drop the `?` of a nullable value (MYT-735).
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

function cell(Object? maybe): Object[] {
    Object[] cell = new Object[1];
    if (maybe != null) { cell[0] = maybe; }
    return cell;
}

function read(Leaf? maybe): string {
    try { Leaf leaf = (Leaf) cell(maybe)[0]; return "" + leaf.size; }
    catch (Exception e) { return e.getMessage(); }
}
function readChain(Leaf? maybe): string {
    try { return "" + ((Leaf) ((Leaf) cell(maybe)[0]).next).size; }
    catch (Exception e) { return e.getMessage(); }
}
function store(Leaf? maybe): string {
    try { Leaf leaf = (Leaf) cell(maybe)[0]; leaf.size = 5; return "" + leaf.size; }
    catch (Exception e) { return e.getMessage(); }
}
function add(Leaf? maybe): string {
    try { Leaf leaf = (Leaf) cell(maybe)[0]; leaf.size += 5; return "" + leaf.size; }
    catch (Exception e) { return e.getMessage(); }
}
function call(Leaf? maybe): string {
    try { Leaf leaf = (Leaf) cell(maybe)[0]; return "" + leaf.grow(); }
    catch (Exception e) { return e.getMessage(); }
}
function point(Point? maybe): string {
    try { Point p = (Point) cell(maybe)[0]; return "" + p.x; }
    catch (Exception e) { return e.getMessage(); }
}

print(read(new Leaf(1)) + " / " + read(null));
print(readChain(new Leaf(1)));
print(store(new Leaf(1)) + " / " + store(null));
print(add(new Leaf(1)) + " / " + add(null));
print(call(new Leaf(1)) + " / " + call(null));
print(point(new Point(1)) + " / " + point(null));

int nulls = 0;
Object[] none = new Object[1];
for (int i = 0; i < 2000; i++) {
    try { Leaf leaf = (Leaf) none[0]; nulls = nulls + leaf.size; }
    catch (Exception e) { nulls = nulls + 1; }
}
print(nulls);
