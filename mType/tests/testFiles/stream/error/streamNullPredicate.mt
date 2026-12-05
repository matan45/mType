// Test: Passing null predicate to stream filter should fail
// Stream operations require non-null functional arguments
// MYT-615: the argument is a `Predicate<Int>?` and filter() declares its parameter
// without `?`, so the call is now a compile error (the interface signature
// records the parameter's nullability). It compiled, and filter() threw
// IllegalArgumentException when called (MYT-572); that run-time check is kept
// by stream/pass/streamNullFunctionsAtRunTime.mt.

import * from "../../lib/collections/ArrayList.mt";
import * from "../../lib/stream/Streams.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/functional/Predicate.mt";

ArrayList<Int> list = new ArrayList<Int>();
list.add(new Int(1));
list.add(new Int(2));

Stream<Int> stream = Streams::fromIterable<Int>(list);

// Pass null predicate - rejected at compile time since MYT-615
Predicate<Int>? nullPredicate = null;
Stream<Int> filtered = stream.filter(nullPredicate);

// (not reached)
filtered.forEach(x -> print(x.getValue()));
