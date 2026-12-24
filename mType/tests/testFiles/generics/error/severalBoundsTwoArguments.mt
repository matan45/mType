// MYT-740: one type parameter, whatever the number of its bounds.
interface Named { function name(): string; }
interface Sized { function size(): int; }
class Item implements Named, Sized {
    public function name(): string { return "item"; }
    public function size(): int { return 4; }
}
class Both<T extends Named, T extends Sized> { }
Both<Item, Item> both = new Both<Item, Item>();
print("unreachable");
