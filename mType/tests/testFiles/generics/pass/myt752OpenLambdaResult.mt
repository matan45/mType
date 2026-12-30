import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";
import * from "../../lib/primitives/Float.mt";
import * from "../../lib/functional/Function.mt";
import * from "../../lib/collections/ArrayList.mt";
import * from "../../lib/interfaces/List.mt";
import * from "../../lib/stream/Stream.mt";
// MYT-752: the `x` of `service.convert(1, x -> x + 1)` is an Int, what the call
// gives is not known: it is read as it was before, in every place for an int. And
// a value of a mapped stream is an object like any other: `sorted()` threw
// "element 3 does not implement Comparable".

interface Service { function <A, B> convert(A item, Function<A, B> how): B; }
class Converts implements Service {
    public constructor() { }
    public function <A, B> convert(A item, Function<A, B> how): B { return how.apply(item); }
}
Service service = new Converts();
Int zero = new Int(0);
string[] names = ["a", "b", "c"];

print(names[service.convert(zero, x -> x + 1)]);
int index = service.convert(zero, x -> x + 2);
print(names[index]);
print(service.convert(zero, x -> x + 1) == 1);
print(service.convert(zero, x -> { Int y = x + 1; y = y * 3; return y; }) == 3);
print(service.convert(zero, x -> { if (x == 0) { return -x - 1; } return x; }) == -1);
print(service.convert(new Int(3), x -> x > 1 ? x : zero) == 3);
print(service.convert(new String("a"), x -> x + "b") == "ab");
print(service.convert(new Float(1.5), x -> x * 2.0) == 3.0);
switch (service.convert(zero, x -> x + 1)) {
    case 1: print("one"); break;
    default: print("other");
}
if (service.convert(zero, x -> x == 0)) { print("zero"); }
Int? none = null;
print(service.convert(zero, x -> { Int? y = none; return y; }) == null);

List<Int> numbers = new ArrayList<Int>();
numbers.add(3);
numbers.add(1);
numbers.add(2);
print(numbers.stream().map(x -> x + 1).sorted().joinToString(","));
print(numbers.stream().map(x -> "s" + x).sorted().joinToString(","));
print(numbers.stream().map(x -> x * 1.5).sorted().joinToString(","));
print(numbers.stream().map(x -> x + 1).filter(x -> x isClassOf Comparable).count());
print(numbers.stream().map(x -> x + 1).filter(x -> x isClassOf String).count());

int sum = 0;
for (int i = 0; i < 3000; i++) {
    if (names[service.convert(zero, x -> x + 1)] == "b") { sum++; }
    if (service.convert(zero, x -> x * 2 + 1) == 1) { sum++; }
}
print(sum);
