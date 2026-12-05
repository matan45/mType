// MYT-578: collect(Collectors::toList<T>()) gathers the elements, in order, into
// a List usable through its interface type (for-each, get, size). Through a
// Stream<T> receiver R is erased, so the target type is written on the variable.
import * from "../../lib/collections/ArrayList.mt";
import * from "../../lib/interfaces/List.mt";
import * from "../../lib/stream/Stream.mt";
import * from "../../lib/stream/Collectors.mt";
import * from "../../lib/primitives/Int.mt";

ArrayList<Int> xs = new ArrayList<Int>();
for (int i = 1; i <= 6; i++) {
    xs.add(new Int(i));
}
List<Int> evens = xs.stream().filter(x -> x.getValue() % 2 == 0).collect(Collectors::toList<Int>());
string out = "";
for (Int e : evens) {
    out = out + e.getValue() + " ";
}
print("evens: " + out + "size " + evens.size() + ", get(1) " + evens.get(1).getValue());
List<Int> one = xs.stream().limit(1).collect(Collectors::toList<Int>());
List<Int> none = xs.stream().filter(x -> x.getValue() > 99).collect(Collectors::toList<Int>());
print("one: " + one.toString() + ", empty: " + none.toString() + " " + none.isEmpty());

// Expected output:
// evens: 2 4 6 size 3, get(1) 4
// one: [1], empty: [] true
