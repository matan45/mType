// Error (MYT-577): average() of an empty stream throws NoSuchElementException
// (there is no float?, so no null result).
import * from "../../lib/stream/Stream.mt";
import * from "../../lib/stream/Streams.mt";
import * from "../../lib/primitives/Int.mt";

float a = Streams::empty<Int>().average(x -> x.getValue() * 1.0);
print("should not reach: " + a);
