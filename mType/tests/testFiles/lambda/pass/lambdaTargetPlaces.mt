// MYT-744: every place that takes a lambda checks it against its target; what
// fits keeps working, in generic code as well.
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";
import * from "../../lib/functional/Function.mt";
import * from "../../lib/functional/Supplier.mt";
import * from "../../lib/collections/ArrayList.mt";

interface Num { function run(int n): int; }
interface Named { function name(): string; }
interface Compare<T> { function of(T a, T b): bool; }

class Pet implements Named {
    public string text;
    public constructor(string text) { this.text = text; }
    public function name(): string { return this.text; }
}

class Shelf<T extends Named> {
    public Function<T, String> label;
    public Compare<T> same = (a, b) -> a.name() == b.name();
    public constructor() { this.label = item -> new String(item.name()); }
    public function louder(): Function<T, String> { return item -> new String(item.name() + "!"); }
    public function relabel(): void { this.label = item -> { return new String("<" + item.name() + ">"); }; }
    public function show(T item): string { return this.label.apply(item) + this.louder().apply(item); }
    public function apply(Function<T, String> f, T item): String { return f.apply(item); }
    public function own(T item): String { return this.apply(x -> new String(x.name() + "?"), item); }
}
function <T> constant(T value): Supplier<Supplier<T>> { return () -> (() -> value); }
function <Item extends Named> namer(): Function<Item, String> { return item -> new String(item.name()); }
function useNum(Num num, int n): int { return num.run(n); }
function <T> useFunction(Function<T, T> f, T value): T { return f.apply(value); }
function useObject(Object o): bool { return o == null; }
function pick(bool first): Num { return first ? (n -> n + 1) : (n -> n - 1); }

Shelf<Pet> shelf = new Shelf<Pet>();
Pet rex = new Pet("rex");
print(shelf.show(rex));
shelf.relabel();
print(shelf.show(rex) + " " + shelf.own(rex) + " " + shelf.same.of(rex, new Pet("rex")));
print(constant(new Int(4)).get().get() + " " + namer<Pet>().apply(rex));

Num num = n -> n;
num = n -> n * 2;
Num? maybe = null;
maybe = n -> n * 3;
int tripled = 0;
if (maybe != null) { tripled = maybe.run(5); }
Num[] nums = [n -> n, n -> n + 10];
nums[0] = n -> n * 4;
print(num.run(5) + " " + tripled + " " + nums[0].run(5) + " " + nums[1].run(5) + " " + pick(true).run(5) + " "
    + pick(false).run(5));
print(useNum(n -> n * 5, 5) + " " + useFunction<Int>(n -> new Int(n + 1), new Int(5)));

Object any = n -> n;
Object[] many = [n -> n, () -> 5];
print(useObject(() -> 5) + " " + (any == null) + " " + many.length);
Supplier<Num> makes = () -> (n -> n * 6);
Supplier<Supplier<Num>> deep = () -> { return () -> (n -> n * 7); };
print(makes.get().run(5) + " " + deep.get().get().run(5));
ArrayList<Num> list = new ArrayList<Num>();
list.add(n -> n * 8);
print(list.get(0).run(5));
