// MYT-584: removeFirst on an empty ArrayDeque throws NoSuchElementException
// (fail-loud, as MYT-571); peekFirstOrNull is the null-returning form.
import * from "../../lib/collections/ArrayDeque.mt";
import * from "../../lib/primitives/Int.mt";

ArrayDeque<Int> d = new ArrayDeque<Int>();
d.addLast(1);
d.removeFirst();
d.removeFirst();
print("unreachable");

// Expected error: NoSuchElementException: ArrayDeque.removeFirst: deque is empty
