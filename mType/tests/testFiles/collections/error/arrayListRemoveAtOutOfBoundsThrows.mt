// Error (MYT-571): ArrayList.removeAt out of range throws
// IndexOutOfBoundsException (it used to return false).
import * from "../../lib/collections/ArrayList.mt";
import * from "../../lib/primitives/Int.mt";

ArrayList<Int> xs = new ArrayList<Int>();
xs.add(new Int(1));
xs.removeAt(3);
print("should not reach");
