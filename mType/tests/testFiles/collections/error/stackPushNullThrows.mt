// Error (MYT-571): Stack used to accept a null element silently.
import * from "../../lib/collections/Stack.mt";
import * from "../../lib/interfaces/Deque.mt";
import * from "../../lib/primitives/Int.mt";

Deque<Int?> d = new Stack<Int?>();
d.push(new Int(1));
d.push(null);
print("should not reach");
