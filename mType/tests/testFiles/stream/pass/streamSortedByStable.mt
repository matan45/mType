// MYT-579: sortedBy is stable (shared merge sort, MYT-576): equal keys keep
// their input order.
import * from "../../lib/stream/Stream.mt";
import * from "../../lib/stream/Streams.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";

String[] words = [new String("bb"), new String("a"), new String("cc"), new String("d"), new String("ee"), new String("f")];
print(Streams::of<String>(words).sortedBy<Int>(w -> new Int(w.length())).joinToString(" "));

// Expected output:
// a d f bb cc ee
