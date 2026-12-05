// MYT-576: Comparators::naturalOrder and reverseOrder on Int and String lists,
// through List-typed receivers and Stream.sortedWith.
import * from "../../lib/collections/ArrayList.mt";
import * from "../../lib/collections/LinkedList.mt";
import * from "../../lib/interfaces/List.mt";
import * from "../../lib/functional/Comparators.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";

List<Int> a = new ArrayList<Int>();
List<String> b = new LinkedList<String>();
int[] nums = [3, 1, 2];
string[] strs = ["b", "c", "a"];
for (int i = 0; i < 3; i++) {
    a.add(new Int(nums[i]));
    b.add(new String(strs[i]));
}
a.sort(Comparators::reverseOrder<Int>());
b.sort(Comparators::reverseOrder<String>());
print("reverse: " + a.toString() + " " + b.toString());
a.sort(Comparators::naturalOrder<Int>());
b.sort(Comparators::naturalOrder<String>());
print("natural: " + a.toString() + " " + b.toString());
Int[] top = a.stream().sortedWith(Comparators::reverseOrder<Int>()).limit(2).toArray();
print("stream top two: " + top[0].getValue() + " " + top[1].getValue());

// Expected output:
// reverse: [3, 2, 1] [c, b, a]
// natural: [1, 2, 3] [a, b, c]
// stream top two: 3 2
