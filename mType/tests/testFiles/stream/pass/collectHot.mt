// MYT-578 hot variant: toList, groupingBy and counting 2000 times over an
// 8-element stream (under the MYT-254 threshold), so collect and the collectors
// are compiled. Totals match the cold arithmetic.
import * from "../../lib/interfaces/List.mt";
import * from "../../lib/interfaces/Map.mt";
import * from "../../lib/stream/Stream.mt";
import * from "../../lib/stream/Streams.mt";
import * from "../../lib/stream/Collectors.mt";
import * from "../../lib/primitives/Int.mt";

Int[] data = [new Int(1), new Int(2), new Int(3), new Int(4), new Int(5), new Int(6), new Int(7), new Int(8)];
int listSizes = 0;
int groupCount = 0;
int odds = 0;
for (int round = 0; round < 2000; round++) {
    List<Int> evens = Streams::of<Int>(data).filter(x -> x.getValue() % 2 == 0).collect(Collectors::toList<Int>());
    listSizes = listSizes + evens.size();
    Map<Int, List<Int>> groups = Streams::of<Int>(data).collect(Collectors::groupingBy<Int, Int>(x -> new Int(x.getValue() % 3)));
    groupCount = groupCount + groups.size();
    Int c = Streams::of<Int>(data).filter(x -> x.getValue() % 2 == 1).collect(Collectors::counting<Int>());
    odds = odds + c.getValue();
}
print("list sizes " + listSizes + ", groups " + groupCount + ", odds " + odds);

// Expected output:
// list sizes 8000, groups 6000, odds 8000
