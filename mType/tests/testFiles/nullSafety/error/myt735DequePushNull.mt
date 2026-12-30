// MYT-735: an interface parameter of a non-null type argument takes no null.
import * from "../../lib/interfaces/Deque.mt";
import * from "../../lib/collections/Stack.mt";
import * from "../../lib/primitives/Int.mt";
Deque<Int> d = new Stack<Int>();
d.push(null);
