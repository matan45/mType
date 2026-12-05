// MYT-571: a list deserialised from an empty JSON list has capacity 0
// (JsonDeserializer_Collections.cpp sets capacity to the element count).
// resize() used to double 0 to 0, so the next add wrote out of bounds. It now
// grows from capacity 0. Same for Stack and ArrayQueue.
import * from "../../lib/json/Json.mt";
import * from "../../lib/collections/ArrayList.mt";
import * from "../../lib/collections/Stack.mt";
import * from "../../lib/collections/ArrayQueue.mt";
import * from "../../lib/primitives/Int.mt";

ArrayList<Int> empty = new ArrayList<Int>();
ArrayList<Int> list = Json::deserializeAs(Json::serialize(empty), "ArrayList");
print("list size: " + list.size());
for (int i = 0; i < 5; i++) {
    list.add(new Int(i * 10));
}
print("list after adds: " + list.size() + " last " + list.last().getValue());

Stack<Int> emptyStack = new Stack<Int>();
Stack<Int> stack = Json::deserializeAs(Json::serialize(emptyStack), "Stack");
print("stack size: " + stack.size());
stack.push(new Int(1));
stack.push(new Int(2));
print("stack after pushes: " + stack.size() + " top " + stack.peek().getValue());

ArrayQueue<Int> emptyQueue = new ArrayQueue<Int>();
ArrayQueue<Int> queue = Json::deserializeAs(Json::serialize(emptyQueue), "ArrayQueue");
print("queue size: " + queue.size());
queue.enqueue(new Int(7));
queue.enqueue(new Int(8));
print("queue after enqueues: " + queue.size() + " front " + queue.peek().getValue());

// Expected output:
// list size: 0
// list after adds: 5 last 40
// stack size: 0
// stack after pushes: 2 top 2
// queue size: 0
// queue after enqueues: 2 front 7
