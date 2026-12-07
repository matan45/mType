// MYT-635: `new T[n]` for a type parameter T is plain storage, null-filled at
// any size, in one and two dimensions. A class that shares the parameter's
// name used to make it an array of that class: from 16 elements a SoA array
// whose fresh slots are not null and which copies what is stored in it.

class K {
    public int a;
    constructor(int a) { this.a = a; }
}

class T {
    public int b;
    constructor(int b) { this.b = b; }
}

class Holder<K> {
    K[] items;
    constructor(int n) { this.items = new K[n]; }
    public function firstIsNull(): bool { return this.items[0] == null; }
    public function put(int i, K item): void { this.items[i] = item; }
    public function get(int i): K { return this.items[i]; }
}

class Grid<T> {
    T[][] cells;
    constructor(int rows, int cols) { this.cells = new T[rows][cols]; }
    public function cornerIsNull(): bool { return this.cells[0][0] == null; }
    public function set(int r, int c, T value): void { this.cells[r][c] = value; }
    public function at(int r, int c): T { return this.cells[r][c]; }
}

print("holder of K, 32 slots, empty: " + new Holder<K>(32).firstIsNull());
print("holder of T, 32 slots, empty: " + new Holder<T>(32).firstIsNull());

Holder<K> h = new Holder<K>(20);
h.put(3, new K(7));
print("holder keeps the object: " + h.get(3).a + " " + (h.get(4) == null));

Grid<T> g = new Grid<T>(2, 20);
print("grid of T, 2 x 20, empty: " + g.cornerIsNull());
g.set(1, 19, new T(5));
print("grid keeps the object: " + g.at(1, 19).b);

// Expected output:
// holder of K, 32 slots, empty: true
// holder of T, 32 slots, empty: true
// holder keeps the object: 7 true
// grid of T, 2 x 20, empty: true
// grid keeps the object: 5
