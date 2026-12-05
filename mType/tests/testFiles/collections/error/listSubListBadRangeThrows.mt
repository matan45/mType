// Error (MYT-574): subList with from > to throws IndexOutOfBoundsException.
import * from "../../lib/collections/LinkedList.mt";
import * from "../../lib/primitives/Int.mt";

LinkedList<Int> xs = new LinkedList<Int>();
xs.add(new Int(1));
xs.add(new Int(2));
xs.subList(2, 1);
print("should not reach");
