// MYT-601: inlined callees have no call frame. A method using its class-level
// T (`o isClassOf T`) was inlined into the compiled loop and resolved T
// against the caller's frame (500 instead of 3000). An inlined generic
// function (`idf<Cat>`) left its staged bindings behind, and the next frame
// push adopted them, so `bd.has(d)` saw T = Cat (100 instead of 3000).
// Callees that use type parameters at run time, and generic callees, are no
// longer inlined.

class Dog {
    public constructor() {}
}

class Cat {
    public constructor() {}
}

class Box<T> {
    public T item;
    public constructor(T item) { this.item = item; }
    public function has(Object o): bool { return o isClassOf T; }
}

function <T> idf(T x): T {
    return x;
}

Box<Dog> bd = new Box<Dog>(new Dog());
Box<Cat> bc = new Box<Cat>(new Cat());
Dog d = new Dog();
Cat c = new Cat();
int dogHits = 0;
int catHits = 0;
int afterGenericCall = 0;
int keptCats = 0;
for (int r = 0; r < 3000; r = r + 1) {
    if (bd.has(d)) { dogHits = dogHits + 1; }
    if (bc.has(d)) { catHits = catHits + 1; }
    Cat kept = idf<Cat>(c);
    if (kept isClassOf Cat) { keptCats = keptCats + 1; }
    if (bd.has(d)) { afterGenericCall = afterGenericCall + 1; }
}
print(dogHits);
print(catHits);
print(afterGenericCall);
print(keptCats);

// Expected output:
// 3000
// 0
// 3000
// 3000
