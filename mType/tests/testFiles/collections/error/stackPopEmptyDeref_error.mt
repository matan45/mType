// Error: Stack.pop() on an empty stack throws NoSuchElementException (MYT-571);
// before MYT-571 it returned null and the dereference below threw.
import * from "../../lib/collections/Stack.mt";
import * from "../../lib/primitives/Int.mt";

Stack<Int> s = new Stack<Int>();
Int v = s.pop();
int x = v.getValue();
print("should not reach: " + x);
