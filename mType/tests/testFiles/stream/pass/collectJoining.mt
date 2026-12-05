// MYT-578: Collectors::joining(separator) joins the elements' toString(); ""
// when empty.
import * from "../../lib/stream/Stream.mt";
import * from "../../lib/stream/Streams.mt";
import * from "../../lib/stream/Collectors.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";

String a = Streams::range(1, 4).collect(Collectors::joining<Int>("-"));
String b = Streams::of<String>([new String("solo")]).collect(Collectors::joining<String>(", "));
String c = Streams::empty<Int>().collect(Collectors::joining<Int>(", "));
print("[" + a + "] [" + b + "] [" + c + "]");

// Expected output:
// [1-2-3] [solo] []
