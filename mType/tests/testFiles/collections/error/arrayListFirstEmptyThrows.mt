// Error (MYT-571): first() on an empty list throws NoSuchElementException
// (it used to return null from a method typed T).
import * from "../../lib/collections/ArrayList.mt";
import * from "../../lib/primitives/Int.mt";

ArrayList<Int> xs = new ArrayList<Int>();
Int v = xs.first();
print("should not reach");
