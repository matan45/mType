// Error (MYT-579): chunk(0) throws IllegalArgumentException when called.
import * from "../../lib/stream/Stream.mt";
import * from "../../lib/stream/Streams.mt";
import * from "../../lib/primitives/Int.mt";

Streams::range(0, 5).chunk(0);
print("should not reach");
