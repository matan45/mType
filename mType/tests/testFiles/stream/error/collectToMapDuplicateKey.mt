// Error (MYT-578): Collectors::toMap throws IllegalStateException on a
// duplicate key.
import * from "../../lib/interfaces/Map.mt";
import * from "../../lib/stream/Stream.mt";
import * from "../../lib/stream/Streams.mt";
import * from "../../lib/stream/Collectors.mt";
import * from "../../lib/primitives/Int.mt";

Int[] nums = [new Int(1), new Int(4), new Int(7)];
Map<Int, Int> m = Streams::of<Int>(nums).collect(Collectors::toMap<Int, Int, Int>(x -> new Int(x.getValue() % 3), x -> x));
print("should not reach");
