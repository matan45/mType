// Test: Passing null predicate to anyMatch should fail.
// Mirrors streamNullPredicate.mt but for the anyMatch terminal op.
// MYT-615: the argument is a `Predicate<Int>?` and anyMatch() declares its parameter
// without `?`, so the call is now a compile error (the interface signature
// records the parameter's nullability). It compiled, and anyMatch() threw
// IllegalArgumentException when called (MYT-572); that run-time check is kept
// by stream/pass/streamNullFunctionsAtRunTime.mt.
import * from "../../lib/collections/ArrayList.mt";
import * from "../../lib/stream/Stream.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/functional/Predicate.mt";

ArrayList<Int> list = new ArrayList<Int>();
list.add(new Int(1));
list.add(new Int(2));

Predicate<Int>? nullPredicate = null;
list.stream().anyMatch(nullPredicate);
