// MYT-600: a type parameter named like an existing class (`Item`) is not a
// concrete type argument. `Bx<Item>` reaches the comparison unsubstituted in
// some positions (diamond construction, inner scopes); treating `Item` as the
// class would report false mismatches against `Bx<Num>`.

class Num {
    public int v;
    public constructor(int v) { this.v = v; }
}

class Bx<T> {
    private T v;
    public constructor(T v) { this.v = v; }
    public function get(): T { return this.v; }
    public function put(T v): void { this.v = v; }
}

class Item {
    public constructor() {}
}

class Shelf<Item> {
    private Bx<Item> slot;
    public constructor(Bx<Item> slot) { this.slot = slot; }
    public function replace(Bx<Item> next): void { this.slot = next; }
    public function current(): Bx<Item> { return this.slot; }
}

Shelf<Num> shelf = new Shelf<Num>(new Bx<Num>(new Num(1)));
shelf.replace(new Bx<Num>(new Num(2)));
Shelf<Num> diamond = new Shelf<>(new Bx<Num>(new Num(3)));
print(shelf.current().get().v);
print(diamond.current().get().v);

// Expected output:
// 2
// 3
