import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/Float.mt";
import * from "../../lib/primitives/Bool.mt";
import * from "../../lib/primitives/String.mt";
import * from "../../lib/functional/Function.mt";
import * from "../../lib/collections/ArrayList.mt";
import * from "../../lib/interfaces/List.mt";
import * from "../../lib/stream/Stream.mt";
// MYT-752: the type that nothing binds goes on: into the lambdas of a stream,
// a member of a `Box<B>`, an element of a `B[]`, what a promise gives, and a
// local without a declared type.

interface Service { function <A, B> convert(A item, Function<A, B> how): B; }
class Converts implements Service {
    public constructor() { }
    public function <A, B> convert(A item, Function<A, B> how): B { return how.apply(item); }
}
Service service = new Converts();
Int one = new Int(1);
class Box<T> {
    public T item;
    public constructor(T item) { this.item = item; }
    public function get(): T { return this.item; }
    public function <U> to(Function<T, U> how): Box<U> { return new Box<U>(how.apply(this.item)); }
}
interface Boxer {
    function <T> box(T item): Box<T>;
    function <A, B> both(A item, Function<A, B> how): B[];
    function <A, B> later(A item, Function<A, B> how): Promise<B>;
}
class Boxes implements Boxer {
    public constructor() { }
    public function <T> box(T item): Box<T> { return new Box<T>(item); }
    public function <A, B> both(A item, Function<A, B> how): B[] {
        B[] all = new B[2];
        all[0] = how.apply(item);
        all[1] = how.apply(item);
        return all;
    }
    public function async <A, B> later(A item, Function<A, B> how): Promise<B> { return how.apply(item); }
}
Boxer boxer = new Boxes();
string[] names = ["a", "b", "c", "d", "e"];
List<Int> numbers = new ArrayList<Int>();
numbers.add(4);
numbers.add(2);

print(numbers.stream().map(x -> x).filter(y -> y == 4).count());
print(numbers.stream().map(x -> x).filter(y -> 4 != y).count());
print(numbers.stream().map(x -> x).anyMatch(y -> y == 2));
print(numbers.stream().map(x -> x).findFirst() == 4);
int found = numbers.stream().map(x -> x).findFirst();
print(names[found]);
print(names[numbers.stream().map(x -> x).map(y -> y).findFirst()]);
numbers.stream().map(x -> x).forEach(y -> print(names[y]));
numbers.stream().map(x -> x).forEach(y -> { int index = y; print(names[index]); });
print(numbers.stream().map(x -> new Bool(x == 2)).filter(y -> y).count());
int least = numbers.stream().map(x -> x).reduce(new Int(9), (a, b) -> { int left = a; return left == 4 ? b : a; });
print(least == 9);
int offset = 4;
print(numbers.stream().map(x -> x).filter(y -> y == offset).count());

print(boxer.box(service.convert(one, x -> x)).get() == 1);
print(names[boxer.box(service.convert(one, x -> x)).item]);
print(boxer.box(service.convert(one, x -> x)).to(y -> y).get() == 1);
print(boxer.box(service.convert(one, x -> x)).to(y -> y == 1).get());
print(boxer.box(boxer.box(service.convert(one, x -> x))).get().get() == 1);
print(boxer.both(one, x -> x)[0] == 1);
print(names[boxer.both(one, x -> x)[1]]);
for (int index : boxer.both(one, x -> x)) { print(names[index]); }

function async run(): Promise<Int> {
    print(await boxer.later(one, x -> x) == 1);
    int awaited = await boxer.later(new Int(2), x -> x);
    print(names[awaited]);
    return one;
}
await run();

function locals(): void {
    kept = service.convert(one, x -> x);
    print(kept == 1);
    print(names[kept]);
    int copy = kept;
    print(copy == 1);
    Function<Int, Int> add = x -> x + (kept == 1 ? 10 : 20);
    print(add.apply(one));
    box = boxer.box(kept);
    print(box.get() == 1);
}
locals();
