// MYT-576: already-sorted and reversed inputs of 20000 elements sort without a
// stack overflow (the recursive quicksort recursed once per element on sorted
// input) and come out ordered.
import * from "../../lib/collections/ArrayList.mt";
import * from "../../lib/functional/Comparators.mt";
import * from "../../lib/primitives/Int.mt";

function checkSorted(ArrayList<Int> xs): bool {
    for (int i = 1; i < xs.size(); i++) {
        if (xs.get(i - 1).getValue() > xs.get(i).getValue()) {
            return false;
        }
    }
    return true;
}

ArrayList<Int> ascending = new ArrayList<Int>(20000);
ArrayList<Int> descending = new ArrayList<Int>(20000);
for (int i = 0; i < 20000; i++) {
    ascending.add(new Int(i));
    descending.add(new Int(20000 - i));
}
ascending.sort(Comparators::naturalOrder<Int>());
descending.sort((a, b) -> a.getValue() - b.getValue());
print("sorted input: " + checkSorted(ascending) + ", first " + ascending.first().getValue() + ", last " + ascending.last().getValue());
print("reversed input: " + checkSorted(descending) + ", first " + descending.first().getValue() + ", last " + descending.last().getValue());

// Expected output:
// sorted input: true, first 0, last 19999
// reversed input: true, first 1, last 20000
