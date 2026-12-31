// MYT-683, MYT-690: a function that waits for its own promise, which nobody
// else holds any more. The collector may remove it, but the program must end
// with the same error as without a collection.
import { Int } from "../../lib/primitives/Int.mt";

class Self { public static Promise<Int>? own = null; }
class Node { public Node? other = null; }

function async waits(): Promise<Int> {
    await delay(1);
    Promise<Int>? own = Self::own;
    if (own == null) { return 0; }
    return await own;
}

function garbage(int pairs): void {
    for (int i = 0; i < pairs; i++) {
        Node a = new Node();
        Node b = new Node();
        a.other = b;
        b.other = a;
    }
}

Self::own = waits();
await delay(20);
Self::own = null;
garbage(20000);
await delay(1);
garbage(20000);
print("script ends");
