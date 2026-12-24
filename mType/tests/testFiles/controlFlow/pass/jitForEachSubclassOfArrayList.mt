import * from "../../lib/collections/ArrayList.mt";
import * from "../../lib/primitives/Int.mt";
// MYT-738: a compiled for-each over an ArrayList variable failed with "Cannot
// access private field 'data'" for a list of a class that extends ArrayList.
class Numbers extends ArrayList<Int> { public constructor() : super() {} }

function fill(ArrayList<Int> list): ArrayList<Int> {
    for (int i = 1; i <= 5; i++) { list.add(new Int(i)); }
    return list;
}
function digits(ArrayList<Int> list): int {
    int n = 0;
    for (Int x : list) { n = n * 10 + x.getValue(); }
    return n;
}

ArrayList<Int> plain = fill(new ArrayList<Int>());
ArrayList<Int> numbers = fill(new Numbers());
int t = 0;
for (int i = 0; i < 300; i++) { t = (t + digits(plain)) % 1000003; }
print(t);
for (int i = 0; i < 300; i++) { t = (t + digits(numbers)) % 1000003; }
print(t);
