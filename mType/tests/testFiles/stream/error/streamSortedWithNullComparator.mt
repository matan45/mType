// Test: Passing null comparator to sorted(Comparator) should fail (MYT-583: was sortedWith).
// MYT-615: the argument is a `Comparator<Int>?` and sorted() declares its parameter
// without `?`, so the call is now a compile error (the interface signature
// records the parameter's nullability). It compiled, and the comparator overload threw
// IllegalArgumentException when called (MYT-572); that run-time check is kept
// by stream/pass/streamNullFunctionsAtRunTime.mt.
import * from "../../lib/collections/ArrayList.mt";
import * from "../../lib/stream/Stream.mt";
import * from "../../lib/functional/Comparator.mt";
import * from "../../lib/primitives/Int.mt";

ArrayList<Int> list = new ArrayList<Int>();
list.add(new Int(3));
list.add(new Int(1));
list.add(new Int(2));

Comparator<Int>? nullComp = null;
Stream<Int> sorted = list.stream().sorted(nullComp);
sorted.toArray();
