import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/Float.mt";
import * from "../../lib/primitives/Bool.mt";
import * from "../../lib/primitives/String.mt";
import * from "../../lib/functional/Function.mt";
// MYT-752: nothing says what the `B` of `service.convert(one, x -> x)` is. The
// Int went into the `int` as an object: `== 1` was false, and its address was
// the index. It is unboxed wherever a primitive is stored, and an int stays one.

interface Service { function <A, B> convert(A item, Function<A, B> how): B; }
class Converts implements Service {
    public constructor() { }
    public function <A, B> convert(A item, Function<A, B> how): B { return how.apply(item); }
}
Service service = new Converts();
Int one = new Int(1);
Float half = new Float(0.5);
Bool yes = new Bool(true);
String word = new String("word");
string[] names = ["a", "b", "c"];

int count = service.convert(one, x -> x);
print(count == 1);
print(names[count]);
float ratio = service.convert(half, x -> x);
print(ratio == 0.5);
bool flag = service.convert(yes, x -> x);
print(flag == true);
string text = service.convert(word, x -> x);
print(text == "word");

count = service.convert(new Int(2), x -> x);
print(names[count]);
count += service.convert(one, x -> x);
print(count == 3);
count = 5 - service.convert(one, x -> x);
print(count == 4);
count = service.convert(one, x -> x + 1);
print(names[count]);
// An int is widened, as in `float f = 1`.
ratio = service.convert(1, x -> x + 1);
print(ratio / 4);

function first(): int { return service.convert(one, x -> x); }
function name(): string { return service.convert(word, x -> x); }
function isOne(int value): bool { return value == 1; }
function <T> isOneIn(T holder, int value): bool { return value == 1; }
print(names[first()]);
print(name() == "word");
print(isOne(service.convert(one, x -> x)));
print(isOneIn<Int>(one, service.convert(one, x -> x)));

class Counter {
    public static int total = service.convert(new Int(7), x -> x);
    public int start = service.convert(new Int(2), x -> x);
    public int value;
    public constructor(int value) { this.value = value; }
    public function add(int more): int { this.value += more; return this.value; }
    public function next(): int { return service.convert(this.value, x -> x + 1); }
    public static function twice(int value): int { return value * 2; }
}
class Named extends Counter {
    public constructor() : super(service.convert(new Int(9), x -> x)) { }
}
Counter counter = new Counter(service.convert(one, x -> x));
print(counter.value == 1);
print(counter.start == 2);
print(Counter::total == 7);
print(new Named().value == 9);
print(counter.add(service.convert(one, x -> x)) == 2);
print(counter.next() == 3);
print(Counter::twice(service.convert(one, x -> x)) == 2);
counter.value = service.convert(new Int(4), x -> x);
print(counter.value == 4);
counter.value += service.convert(new Int(4), x -> x);
print(counter.value == 8);
Counter::total = service.convert(new Int(8), x -> x);
print(Counter::total == 8);

int[] numbers = new int[service.convert(new Int(3), x -> x)];
print(numbers.length);
numbers[service.convert(one, x -> x)] = service.convert(new Int(6), x -> x);
print(numbers[1] == 6);
numbers[1] += service.convert(one, x -> x);
print(numbers[1] == 7);
int[] listed = [service.convert(one, x -> x), 2];
print(listed[0] == 1);
int[][] grid = new int[service.convert(new Int(2), x -> x)][service.convert(new Int(3), x -> x)];
grid[service.convert(one, x -> x)][service.convert(one, x -> x)] = service.convert(one, x -> x);
print(grid[1][1] == 1);
print(grid[1].length);

bool either = count > 100;
print(names[either ? service.convert(one, x -> x) : 2]);
int chosen = either ? 0 : service.convert(one, x -> x);
print(names[chosen]);
Function<Int, Int> plain = x -> x;
print(plain.apply(one) == 1);
