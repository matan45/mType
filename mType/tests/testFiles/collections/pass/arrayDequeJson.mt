// MYT-584 AC5: an ArrayDeque round-trips through JSON. It is not a collection
// the runtime knows by name, so it serialises as a plain object (its fields,
// ring layout included) and deserialises to a deque with the same elements in
// the same order that keeps working at both ends. An empty one also round-trips.
import * from "../../lib/json/Json.mt";
import * from "../../lib/collections/ArrayDeque.mt";
import * from "../../lib/primitives/Int.mt";

ArrayDeque<Int> d = new ArrayDeque<Int>();
d.addLast(new Int(2));
d.addFirst(new Int(1));
d.addLast(new Int(3));
string json = Json::serialize(d);
ArrayDeque<Int> r = Json::deserializeAs(json, "ArrayDeque");
print("restored " + r.toString() + " size " + r.size() + " same text " + (r.toString() == d.toString()));
r.addFirst(new Int(0));
r.addLast(new Int(4));
print("still a deque " + r.toString() + " " + r.removeLast() + " " + r.removeFirst());

ArrayDeque<Int> empty = Json::deserializeAs(Json::serialize(new ArrayDeque<Int>()), "ArrayDeque");
empty.addLast(new Int(7));
empty.addFirst(new Int(6));
print("empty round trip then use " + empty.toString());

// Expected output:
// restored [1, 2, 3] size 3 same text true
// still a deque [0, 1, 2, 3, 4] 4 0
// empty round trip then use [6, 7]
