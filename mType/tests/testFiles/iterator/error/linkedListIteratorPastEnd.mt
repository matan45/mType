// Error (MYT-571): LinkedListIterator (LinkedList) next() past the end throws NoSuchElementException.
// Before MYT-571 it printed an error and returned null, and this fixture
// passed only because the script then dereferenced the null.
import * from "../../lib/collections/LinkedList.mt";
import * from "../../lib/Iterator.mt";
import * from "../../lib/primitives/Int.mt";

LinkedList<Int> list = new LinkedList<Int>();
list.add(new Int(7));
list.add(new Int(8));

Iterator<Int> iter = list.iterator();
iter.next();
iter.next();
iter.next();
print("should not reach");
