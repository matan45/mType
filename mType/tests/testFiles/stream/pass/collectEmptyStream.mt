// MYT-578: every collector on an empty stream gives an empty (or zero) result.
import * from "../../lib/interfaces/List.mt";
import * from "../../lib/interfaces/Set.mt";
import * from "../../lib/interfaces/Map.mt";
import * from "../../lib/stream/Stream.mt";
import * from "../../lib/stream/Streams.mt";
import * from "../../lib/stream/Collectors.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/Bool.mt";
import * from "../../lib/primitives/String.mt";

List<Int> l = Streams::empty<Int>().collect(Collectors::toList<Int>());
Set<Int> s = Streams::empty<Int>().collect(Collectors::toSet<Int>());
Map<Int, Int> m = Streams::empty<Int>().collect(Collectors::toMap<Int, Int, Int>(x -> x, x -> x));
Map<Int, List<Int>> g = Streams::empty<Int>().collect(Collectors::groupingBy<Int, Int>(x -> x));
Map<Bool, List<Int>> p = Streams::empty<Int>().collect(Collectors::partitioningBy<Int>(x -> true));
Int c = Streams::empty<Int>().collect(Collectors::counting<Int>());
String j = Streams::empty<Int>().collect(Collectors::joining<Int>(","));
print(l.size() + " " + s.size() + " " + m.size() + " " + g.size() + " " + p.size() + " " + c.getValue() + " [" + j + "]");

// Expected output:
// 0 0 0 0 2 0 []
