// Test: Passing null consumer to forEach should fail
// forEach terminal operation requires non-null consumer
// MYT-615: the argument is a `Consumer<Int>?` and forEach() declares its parameter
// without `?`, so the call is now a compile error (the interface signature
// records the parameter's nullability). It compiled, and forEach() threw
// IllegalArgumentException when called (MYT-572); that run-time check is kept
// by stream/pass/streamNullFunctionsAtRunTime.mt.

import * from "../../lib/collections/ArrayList.mt";
import * from "../../lib/stream/Streams.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/functional/Consumer.mt";

ArrayList<Int> list = new ArrayList<Int>();
list.add(new Int(100));
list.add(new Int(200));

Stream<Int> stream = Streams::fromIterable<Int>(list);

// Pass null consumer - this should cause error
Consumer<Int>? nullConsumer = null;
stream.forEach(nullConsumer);
