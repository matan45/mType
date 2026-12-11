// MYT-578: Collectors::partitioningBy always returns both keys, true and false,
// even when one side (or the stream) is empty.
import * from "../../lib/interfaces/Map.mt";
import * from "../../lib/interfaces/List.mt";
import * from "../../lib/stream/Stream.mt";
import * from "../../lib/stream/Streams.mt";
import * from "../../lib/stream/Collectors.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/Bool.mt";

Int[] nums = [new Int(1), new Int(2), new Int(3), new Int(4), new Int(5)];
Map<Bool, List<Int>> parts = Streams::of<Int>(nums).collect(Collectors::partitioningBy<Int>(x -> x.getValue() > 2));
print("true " + parts.get(new Bool(true)).toString() + ", false " + parts.get(new Bool(false)).toString());
Map<Bool, List<Int>> allTrue = Streams::of<Int>(nums).collect(Collectors::partitioningBy<Int>(x -> true));
print("all true: size " + allTrue.size() + ", false side " + allTrue.get(new Bool(false)).toString());
Map<Bool, List<Int>> none = Streams::empty<Int>().collect(Collectors::partitioningBy<Int>(x -> true));
print("empty stream: size " + none.size() + ", " + none.get(new Bool(true)).toString() + " " + none.get(new Bool(false)).toString());

// Expected output:
// true [3, 4, 5], false [1, 2]
// all true: size 2, false side []
// empty stream: size 2, [] []
