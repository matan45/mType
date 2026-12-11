// MYT-577: minBy / maxBy pick the element with the smallest / largest key (K
// implements Comparable); null on an empty stream.
import * from "../../lib/stream/Stream.mt";
import * from "../../lib/stream/Streams.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";

String[] words = [new String("pear"), new String("fig"), new String("banana"), new String("kiwi")];
String? shortest = Streams::of<String>(words).minBy<Int>(w -> new Int(w.length()));
String? longest = Streams::of<String>(words).maxBy<Int>(w -> new Int(w.length()));
String? firstAlpha = Streams::of<String>(words).minBy<String>(w -> w);
if (shortest != null && longest != null && firstAlpha != null) {
    print("shortest " + shortest + ", longest " + longest + ", first alphabetically " + firstAlpha);
}
String? none = Streams::empty<String>().minBy<Int>(w -> new Int(w.length()));
print("empty is null: " + (none == null));

// Expected output:
// shortest fig, longest banana, first alphabetically banana
// empty is null: true
