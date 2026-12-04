// Test: Stream reuse after intermediate operation followed by terminal operation
// Intermediate operations should consume the stream they are called on.
// DOES NOT THROW today: filter() never marks the parent consumed (MYT-572 canary).

import * from "../../lib/collections/ArrayList.mt";
import * from "../../lib/stream/Streams.mt";
import * from "../../lib/primitives/Int.mt";

ArrayList<Int> list = new ArrayList<Int>();
list.add(new Int(10));
list.add(new Int(20));
list.add(new Int(30));

Stream<Int> stream = Streams::fromIterable<Int>(list);

// Create intermediate stream and consume it
Stream<Int> filtered = stream.filter(x -> x.getValue() > 15);
int count = filtered.count();
print("Filtered count: " + count);

// Try to use the original stream - this should throw
// (today it iterates the already-drained source and prints nothing)
stream.forEach(x -> print(x.getValue()));
