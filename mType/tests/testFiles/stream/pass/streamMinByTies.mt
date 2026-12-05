// MYT-577: minBy and maxBy return the FIRST element among ties.
import * from "../../lib/stream/Stream.mt";
import * from "../../lib/stream/Streams.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";

String[] words = [new String("bb"), new String("a1"), new String("c"), new String("a2"), new String("dd")];
String? minLen = Streams::of<String>(words).minBy<Int>(w -> new Int(w.length()));
String? maxLen = Streams::of<String>(words).maxBy<Int>(w -> new Int(w.length()));
if (minLen != null && maxLen != null) {
    print("min length (one tie-free) " + minLen + ", max length (first of four) " + maxLen);
}
String[] pairs = [new String("x1"), new String("y1"), new String("x2"), new String("y2")];
String? firstShort = Streams::of<String>(pairs).minBy<Int>(w -> new Int(w.length()));
if (firstShort != null) {
    print("all tied: " + firstShort);
}

// Expected output:
// min length (one tie-free) c, max length (first of four) bb
// all tied: x1
