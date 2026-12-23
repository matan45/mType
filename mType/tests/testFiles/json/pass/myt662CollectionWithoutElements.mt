// MYT-662: a collection whose JSON has no "elements" (or "entries") is empty
// and usable; its size used to read null.
import * from "../../lib/json/Json.mt";
import * from "../../lib/collections/ArrayList.mt";
import * from "../../lib/collections/LinkedList.mt";
import * from "../../lib/collections/Stack.mt";
import * from "../../lib/collections/ArrayQueue.mt";
import * from "../../lib/collections/HashMap.mt";
import * from "../../lib/primitives/Int.mt";

function listJson(string type): string {
    return "{\"__type\":\"" + type + "\",\"__collection\":\"list\",\"__generics\":{\"T\":\"Int\"}}";
}

ArrayList<Int> list = Json::deserializeAs(listJson("ArrayList"), "ArrayList");
print(list.size());
list.add(new Int(3));
print(list.size() + " " + list.get(0).getValue());

LinkedList<Int> linked = Json::deserializeAs(listJson("LinkedList"), "LinkedList");
print(linked.size());
linked.add(new Int(4));
print(linked.size() + " " + linked.get(0).getValue());

Stack<Int> stack = Json::deserializeAs(listJson("Stack"), "Stack");
print(stack.size());
stack.push(new Int(5));
print(stack.size() + " " + stack.pop().getValue());

ArrayQueue<Int> queue = Json::deserializeAs(listJson("ArrayQueue"), "ArrayQueue");
print(queue.size());

HashMap<Int, Int> map = Json::deserializeAs(
    "{\"__type\":\"HashMap\",\"__collection\":\"map\",\"__generics\":{\"K\":\"Int\",\"V\":\"Int\"}}", "HashMap");
print(map.size());
