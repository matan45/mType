// MYT-620 (item 9): a for-each source typed by a type parameter with no
// Iterable bound is a compile error that says so. The message used to be
// "class definition not found".
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/collections/ArrayList.mt";

function <T> walk(T src): void {
    for (Int v : src) { print(v.getValue()); }
}

ArrayList<Int> xs = new ArrayList<Int>();
xs.add(new Int(1));
walk<ArrayList<Int>>(xs);
