// MYT-614 (item 3): no arguments to a method inherited from a parent
// interface. add(T item) is declared on Collection, which Queue extends; the
// call used to compile and fail at run time. Pinned to the compile-time
// message.
import * from "../../lib/collections/ArrayQueue.mt";
import * from "../../lib/interfaces/Queue.mt";
import * from "../../lib/primitives/Int.mt";

function main(): void {
    Queue<Int> q = new ArrayQueue<Int>();
    q.add();
}
main();
