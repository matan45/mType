// MYT-579: sortedBy(keyFn) sorts by a Comparable key, lazily.
import * from "../../lib/stream/Stream.mt";
import * from "../../lib/stream/Streams.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";

String[] words = [new String("pear"), new String("fig"), new String("banana")];
print("by length: " + Streams::of<String>(words).sortedBy<Int>(w -> new Int(w.length())).joinToString(" "));
print("by text: " + Streams::of<String>(words).sortedBy<String>(w -> w).joinToString(" "));
int pulls = 0;
Stream<String> lazy = Streams::of<String>(words).peek(w -> { pulls = pulls + 1; }).sortedBy<Int>(w -> new Int(w.length()));
print("before terminal " + pulls + ", after " + lazy.count() + " " + pulls);

// Expected output:
// by length: fig pear banana
// by text: banana fig pear
// before terminal 0, after 3 3
