// MYT-603 (4): forwarding `inner<T[]>` from a generic caller. The compiler
// treated a type argument as forwarded only when the whole argument was an
// in-scope type parameter, so `T[]` was bound as the literal string "T[]"
// and `isClassOf U` in the callee compared against it. The VM now
// substitutes the caller's T inside the forwarded value, for free functions
// and for generic methods alike.

class Dog {
    public constructor() {}
}

class Cat {
    public constructor() {}
}

function <U> isU(Object o): bool {
    return o isClassOf U;
}

function <U> asU(Object o): U {
    return (U) o;
}

function <T> isArrayOfT(Object o): bool {
    return isU<T[]>(o);
}

function <T> castArrayOfT(Object o): T[] {
    return asU<T[]>(o);
}

class Checker {
    public constructor() {}
    public function <U> holds(Object o): bool { return o isClassOf U; }
}

function <T> methodIsArrayOfT(Checker c, Object o): bool {
    return c.holds<T[]>(o);
}

Dog[] dogs = new Dog[2];
Cat[] cats = new Cat[1];
Checker checker = new Checker();

print(isArrayOfT<Dog>(dogs));
print(isArrayOfT<Dog>(cats));
print(isArrayOfT<Cat>(cats));
Dog[] back = castArrayOfT<Dog>(dogs);
print(back.length);
print(methodIsArrayOfT<Dog>(checker, dogs));
print(methodIsArrayOfT<Cat>(checker, dogs));

// Past the JIT thresholds.
int hits = 0;
int wrong = 0;
for (int r = 0; r < 3000; r = r + 1) {
    if (isArrayOfT<Dog>(dogs)) { hits = hits + 1; }
    if (isArrayOfT<Dog>(cats)) { wrong = wrong + 1; }
}
print(hits);
print(wrong);

// Expected output:
// true
// false
// true
// 2
// true
// false
// 3000
// 0
