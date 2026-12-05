// MYT-574: firstOrNull() / lastOrNull() return T?: the element, or null on an
// empty list, where first() / last() throw NoSuchElementException (MYT-571).
// The result is narrowed with a null check before use.
import * from "../../lib/collections/ArrayList.mt";
import * from "../../lib/collections/LinkedList.mt";
import * from "../../lib/interfaces/List.mt";
import * from "../../lib/primitives/Int.mt";

function describe(string name, List<Int> xs): void {
    Int? f = xs.firstOrNull();
    Int? l = xs.lastOrNull();
    string fs = "null";
    string ls = "null";
    if (f != null) { fs = "" + f.getValue(); }
    if (l != null) { ls = "" + l.getValue(); }
    print(name + ": first " + fs + ", last " + ls);
}

List<Int> a = new ArrayList<Int>();
List<Int> b = new LinkedList<Int>();
describe("empty ArrayList", a);
describe("empty LinkedList", b);
a.add(new Int(3)); a.add(new Int(9));
b.add(new Int(4));
describe("ArrayList", a);
describe("LinkedList", b);

ArrayList<Int> direct = new ArrayList<Int>();
Int? none = direct.firstOrNull();
print("class receiver empty is null: " + (none == null));

// Expected output:
// empty ArrayList: first null, last null
// empty LinkedList: first null, last null
// ArrayList: first 3, last 9
// LinkedList: first 4, last 4
// class receiver empty is null: true
