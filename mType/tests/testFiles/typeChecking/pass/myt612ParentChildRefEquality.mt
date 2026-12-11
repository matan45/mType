// MYT-612: `==` and `!=` between two references compile when both could
// point at the same object, as in Java: a parent-typed and a child-typed
// reference, an interface and a class a subclass could make implement it,
// or two type parameters. They required identical class names.
interface Named {
    function name(): string;
}

class Animal {
    public constructor() { }
}

class Dog extends Animal {
    public constructor() : super() { }
}

class Cat extends Animal implements Named {
    public constructor() : super() { }
    public function name(): string { return "cat"; }
}

function <T, U> same(T x, U y): bool {
    return x == y;
}

function countSame(Animal a, Dog d, int n): int {
    int hits = 0;
    for (int i = 0; i < n; i = i + 1) {
        if (a == d) { hits = hits + 1; }
        if (d != a) { hits = hits + 100; }
    }
    return hits;
}

Dog d = new Dog();
Animal a = d;
Animal other = new Animal();
print(a == d);
print(d == a);
print(other != d);

Named n = new Cat();
print(n == a);
print(same(d, a));
print(same(d, other));
print(countSame(a, d, 3000));
print(countSame(other, d, 3000));

// Expected output:
// true
// true
// true
// false
// true
// false
// 3000
// 300000
