// MYT-579: distinctBy keeps the first element of each distinct key.
import * from "../../lib/stream/Stream.mt";
import * from "../../lib/stream/Streams.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";

String[] words = [new String("apple"), new String("avocado"), new String("banana"), new String("blueberry"), new String("cherry")];
print("by first letter: " + Streams::of<String>(words).distinctBy<String>(w -> w.substring(0, 1)).joinToString(" "));
print("by length: " + Streams::of<String>(words).distinctBy<Int>(w -> new Int(w.length())).joinToString(" "));

// Expected output:
// by first letter: apple banana cherry
// by length: apple avocado banana blueberry
