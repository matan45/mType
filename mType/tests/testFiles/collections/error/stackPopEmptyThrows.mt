// Error (MYT-571): pop() on an empty stack throws NoSuchElementException.
import * from "../../lib/collections/Stack.mt";
import * from "../../lib/primitives/Int.mt";

Stack<Int> s = new Stack<Int>();
s.push(new Int(1));
s.pop();
s.pop();
print("should not reach");
