// MYT-630: hot-loop benchmark for explicit method type arguments on an
// INTERFACE receiver. Each call stages its type argument by position
// (BIND_TYPE_ARGS "#0"), dispatches through the interface (inline caches,
// two implementations at one site) and renames the argument to the callee's
// own type parameter when its frame is pushed (one implementation names it
// `T`, the other `A`). Companion to generic_dispatch_hot.mt (static calls,
// staged by name) and method_dispatch.mt (no type arguments): the rename runs
// only on calls that stage type arguments.

class Animal {
    public constructor() {}
}

class Dog extends Animal {
    public constructor() : super() {}
}

class Cat extends Animal {
    public constructor() : super() {}
}

interface Checker {
    function <T> isA(Animal a): bool;
}

class SameNames implements Checker {
    public constructor() {}
    public function <T> isA(Animal a): bool { return a isClassOf T; }
}

class OtherNames implements Checker {
    public constructor() {}
    public function <A> isA(Animal a): bool { return a isClassOf A; }
}

Animal[] zoo = new Animal[6];
zoo[0] = new Dog();
zoo[1] = new Cat();
zoo[2] = new Dog();
zoo[3] = new Dog();
zoo[4] = new Cat();
zoo[5] = new Dog();

Checker same = new SameNames();
Checker other = new OtherNames();

int N = 500000;
int dogHits = 0;
int catHits = 0;

for (int i = 0; i < N; i = i + 1) {
    Animal a = zoo[i % 6];
    Checker c = same;
    if (i % 2 == 1) {
        c = other;
    }
    if (c.isA<Dog>(a)) {
        dogHits = dogHits + 1;
    }
    if (c.isA<Cat>(a)) {
        catHits = catHits + 1;
    }
}

print("generic_instance_dispatch_hot dogs=" + dogHits + " cats=" + catHits);
