// Error (MYT-578): a collector is single-use; collecting a second stream with
// the same collector throws IllegalStateException.
import * from "../../lib/interfaces/List.mt";
import * from "../../lib/stream/Stream.mt";
import * from "../../lib/stream/Streams.mt";
import * from "../../lib/stream/Collector.mt";
import * from "../../lib/stream/Collectors.mt";
import * from "../../lib/primitives/Int.mt";

Collector<Int, List<Int>> toList = Collectors::toList<Int>();
List<Int> first = Streams::range(0, 3).collect(toList);
print("first " + first.size());
List<Int> second = Streams::range(0, 3).collect(toList);
print("should not reach");
