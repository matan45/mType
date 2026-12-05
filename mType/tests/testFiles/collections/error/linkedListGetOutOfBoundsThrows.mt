// Error (MYT-571): LinkedList.get out of range throws IndexOutOfBoundsException
// (it used to print and return null).
import * from "../../lib/collections/LinkedList.mt";
import * from "../../lib/primitives/Int.mt";

LinkedList<Int> xs = new LinkedList<Int>();
xs.add(new Int(1));
xs.add(new Int(2));
Int v = xs.get(5);
print("should not reach");
