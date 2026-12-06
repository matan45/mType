// MYT-586 AC7: a PriorityQueue does not round-trip through JSON: its comparator
// is a function value, so Json.serialize throws UnsupportedOperationException
// naming the field (it used to write null and the restored queue failed on
// first use).
import * from "../../lib/json/Json.mt";
import * from "../../lib/collections/PriorityQueue.mt";
import * from "../../lib/primitives/Int.mt";

PriorityQueue<Int> pq = PriorityQueue::natural<Int>();
pq.enqueue(2);
string json = Json::serialize(pq);
print(json);

// Expected error: UnsupportedOperationException: Json.serialize: a function value (field 'comparator' of 'PriorityQueue') cannot be represented in JSON
