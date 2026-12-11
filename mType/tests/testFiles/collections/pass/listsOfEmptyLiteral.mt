// MYT-588 AC7: Lists::of<Int>([]) - an empty array literal takes its element
// type from the explicit type argument, so it compiles and gives an empty
// unmodifiable list (an untyped empty literal elsewhere is ambiguous).
import * from "../../lib/utils/Lists.mt";
import * from "../../lib/primitives/Int.mt";

List<Int> e = Lists::of<Int>([]);
print("size " + e.size() + " isEmpty " + e.isEmpty() + " toString " + e.toString());

// Expected output:
// size 0 isEmpty true toString []
