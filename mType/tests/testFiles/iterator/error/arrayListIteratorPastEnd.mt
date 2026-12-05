// Error (MYT-571): ListIterator (ArrayList) next() past the end throws NoSuchElementException.
// Before MYT-571 it printed an error and returned null, and this fixture
// passed only because the script then dereferenced the null.
import * from "../../lib/collections/ArrayList.mt";
import * from "../../lib/Iterator.mt";
import * from "../../lib/primitives/Int.mt";

ArrayList<Int> list = new ArrayList<Int>();
list.add(new Int(10));
list.add(new Int(20));

Iterator<Int> iter = list.iterator();
iter.next();
iter.next();
iter.next();
print("should not reach");
