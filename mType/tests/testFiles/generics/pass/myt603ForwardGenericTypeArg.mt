// MYT-603 (4): forwarding `inner<Bx<T>>` and `inner<Pair<T, Tag>>` from a
// generic caller. Both used to bind the literal strings "Bx<T>" and
// "Pair<T,Tag>". The VM now substitutes the caller's T inside them. Bound
// names are also staged in the ", " spelling the runtime uses when it
// rebuilds an object's full type name: call-site type arguments were parsed
// as "Pair<Dog,Tag>", so even a concrete `isU<Pair<Dog, Tag>>` was false.

class Dog {
    public constructor() {}
}

class Cat {
    public constructor() {}
}

class Tag {
    public constructor() {}
}

class Bx<T> {
    public T value;
    public constructor(T value) { this.value = value; }
}

class Pair<A, B> {
    public A first;
    public B second;
    public constructor(A first, B second) {
        this.first = first;
        this.second = second;
    }
}

function <U> isU(Object o): bool {
    return o isClassOf U;
}

function <T> isBoxOfT(Object o): bool {
    return isU<Bx<T>>(o);
}

function <T> isPairOfTAndTag(Object o): bool {
    return isU<Pair<T, Tag>>(o);
}

Bx<Dog> dogBox = new Bx<Dog>(new Dog());
Bx<Cat> catBox = new Bx<Cat>(new Cat());
Pair<Dog, Tag> pair = new Pair<Dog, Tag>(new Dog(), new Tag());

print(isBoxOfT<Dog>(dogBox));
print(isBoxOfT<Dog>(catBox));
print(isPairOfTAndTag<Dog>(pair));
print(isPairOfTAndTag<Cat>(pair));
print(isU<Pair<Dog, Tag>>(pair));
print(isU<Pair<Dog,Tag>>(pair));
print(isU<Pair<Cat, Tag>>(pair));

// Expected output:
// true
// false
// true
// false
// true
// true
// false
