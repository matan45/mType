import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";

// MYT-740: `<T extends A, T extends B>` declares one type parameter with two
// bounds, so every use takes one type argument. It counted as two.
interface Named { function name(): string; }
interface Sized { function size(): int; }
interface Loud { function shout(): string; }

class Item implements Named, Sized, Loud {
    private string text;
    public constructor(string text) { this.text = text; }
    public function name(): string { return this.text; }
    public function size(): int { return this.text.length(); }
    public function shout(): string { return this.text + "!"; }
}

class Both<T extends Named, T extends Sized> {
    private T value;
    public constructor(T value) { this.value = value; }
    public function show(): string { return this.value.name() + this.value.size(); }
    public function <U extends Named, U extends Loud> join(U other): string {
        return this.show() + "/" + other.name() + other.shout();
    }
    public static function <S extends Named, S extends Sized> measure(S one): int { return one.name().length() + one.size(); }
}

// Another parameter after, before and bounded by one with several bounds.
class Mixed<First, T extends Named, T extends Sized, T extends Loud, Last extends T> {
    public First first;
    public Last last;
    public constructor(First first, Last last) { this.first = first; this.last = last; }
    public function show(): string { return this.last.name() + this.last.size() + this.last.shout(); }
}

interface Shower<T extends Named, T extends Sized> { function show(T one): string; }
class Plain implements Shower<Item> {
    public constructor() {}
    public function show(Item one): string { return one.name() + ":" + one.size(); }
}

interface Reader { function <T extends Named, T extends Sized> read(T one): string; }
class Quiet implements Reader {
    public constructor() {}
    public function <T extends Named, T extends Sized> read(T one): string { return one.name() + "-" + one.size(); }
}

function <T extends Named, T extends Sized> describe(T one): string { return one.name() + "=" + one.size(); }

Item item = new Item("pear");
print(new Both<Item>(item).show());
print(new Both<Item>(item).join<Item>(new Item("fig")));
print(Both::measure<Item>(item));
print(describe<Item>(item) + " " + describe(item));

Mixed<Int, Item, Item> mixed = new Mixed<Int, Item, Item>(new Int(1), item);
print(mixed.show() + " " + mixed.first.getValue());

Shower<Item> shower = new Plain();
print(shower.show(item));
Shower<Item> written = one -> one.name() + "~" + one.size();
print(written.show(item));
Reader reader = new Quiet();
print(reader.read<Item>(item));

int total = 0;
for (int i = 0; i < 5000; i++) {
    Both<Item> both = new Both<Item>(item);
    total = total + both.show().length() + Both::measure<Item>(item) + describe<Item>(item).length();
}
print(total);
