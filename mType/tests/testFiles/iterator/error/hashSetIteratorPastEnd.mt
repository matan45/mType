// Error (MYT-571): HashSetIterator (HashSet) next() past the end throws NoSuchElementException.
// Before MYT-571 it printed an error and returned null, and this fixture
// passed only because the script then dereferenced the null.
import * from "../../lib/collections/HashSet.mt";
import * from "../../lib/Iterator.mt";
import * from "../../lib/primitives/Int.mt";

HashSet<Int> s = new HashSet<Int>();
s.add(new Int(1));
s.add(new Int(2));

Iterator<Int> iter = s.iterator();
iter.next();
iter.next();
iter.next();
print("should not reach");
