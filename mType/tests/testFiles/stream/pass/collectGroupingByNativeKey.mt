// MYT-578: Collectors::groupingBy with Int keys and String keys (native-store
// maps): each group keeps encounter order. Groups are looked up by key, since
// map order is unspecified.
import * from "../../lib/interfaces/Map.mt";
import * from "../../lib/interfaces/List.mt";
import * from "../../lib/stream/Stream.mt";
import * from "../../lib/stream/Streams.mt";
import * from "../../lib/stream/Collectors.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";

Int[] nums = [new Int(1), new Int(2), new Int(3), new Int(4), new Int(5), new Int(6), new Int(7)];
Map<Int, List<Int>> byMod = Streams::of<Int>(nums).collect(Collectors::groupingBy<Int, Int>(x -> new Int(x.getValue() % 3)));
print("mod 0: " + byMod.get(new Int(0)).toString() + ", mod 1: " + byMod.get(new Int(1)).toString() + ", mod 2: " + byMod.get(new Int(2)).toString());

String[] words = [new String("apple"), new String("bean"), new String("avocado"), new String("beet"), new String("corn")];
Map<String, List<String>> byFirst = Streams::of<String>(words).collect(Collectors::groupingBy<String, String>(w -> w.substring(0, 1)));
print("groups " + byFirst.size() + ", a: " + byFirst.get(new String("a")).toString() + ", b: " + byFirst.get(new String("b")).toString());
Map<Int, List<Int>> none = Streams::empty<Int>().collect(Collectors::groupingBy<Int, Int>(x -> x));
print("empty " + none.isEmpty());

// Expected output:
// mod 0: [3, 6], mod 1: [1, 4, 7], mod 2: [2, 5]
// groups 3, a: [apple, avocado], b: [bean, beet]
// empty true
