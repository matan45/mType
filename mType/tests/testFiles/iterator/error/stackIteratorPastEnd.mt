// Error (MYT-571): StackIterator (Stack) next() past the end throws NoSuchElementException.
// Before MYT-571 it printed an error and returned null, and this fixture
// passed only because the script then dereferenced the null.
import * from "../../lib/collections/Stack.mt";
import * from "../../lib/Iterator.mt";
import * from "../../lib/primitives/Int.mt";

Stack<Int> s = new Stack<Int>();
s.push(new Int(1));
s.push(new Int(2));

Iterator<Int> iter = s.iterator();
iter.next();
iter.next();
iter.next();
print("should not reach");
