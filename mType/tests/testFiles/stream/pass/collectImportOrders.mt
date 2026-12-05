// MYT-578: Collector, Stream and Collectors import with no cycle whatever the
// order; this file imports Collectors first, then Stream, then the collections.
import * from "../../lib/stream/Collectors.mt";
import * from "../../lib/stream/Stream.mt";
import * from "../../lib/stream/Collector.mt";
import * from "../../lib/collections/HashMap.mt";
import * from "../../lib/collections/ArrayList.mt";
import * from "../../lib/interfaces/List.mt";
import * from "../../lib/primitives/Int.mt";

ArrayList<Int> xs = new ArrayList<Int>();
xs.add(new Int(1));
xs.add(new Int(2));
List<Int> copy = xs.stream().collect(Collectors::toList<Int>());
print("collected " + copy.size());

// Expected output:
// collected 2
