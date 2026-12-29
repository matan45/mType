// MYT-752: a `new K<>(dog)` or a `boxOf(dog)` is a K<Animal> where one is taken.
// Among overloads that counts only when none takes the K<Dog> that it is
// otherwise, so a call runs what it ran before.
class Animal { public constructor() { } }
class Dog extends Animal { public constructor() : super() { } }
class Cat extends Animal { public constructor() : super() { } }
class Rock { public constructor() { } }
class K<T> { public T v; public constructor(T v) { this.v = v; } }
class Pair<T> { public T a; public T b; public constructor(T a, T b) { this.a = a; this.b = b; } }
function <T> boxOf(T v): K<T> { return new K<T>(v); }
function <T> pairOf(T a, T b): Pair<T> { return new Pair<T>(a, b); }

function f(K<Animal> k): string { return "animals " + (k isClassOf K<Animal>); }
function f(K<Rock> k): string { return "rocks"; }
function f(int n): string { return "int"; }

function g(K<Animal> k): string { return "animals"; }
function g(K<Dog> k): string { return "dogs " + (k isClassOf K<Dog>); }

function h(K<Animal> k): string { return "animals"; }
function h(Object o): string { return "object " + (o isClassOf K<Dog>); }

function p(Pair<Object> pair): string { return "objects " + (pair isClassOf Pair<Object>); }
function p(Rock rock): string { return "rock"; }

class Taker {
    public string made;
    public constructor(K<Animal> k) { this.made = "animals"; }
    public constructor(K<Rock> k) { this.made = "rocks"; }
    public function take(K<Animal> k, int n): string { return "animals " + (k isClassOf K<Animal>); }
    public function take(K<Rock> k, int n): string { return "rocks"; }
    public static function give(K<Animal> k): string { return "animals " + (k isClassOf K<Animal>); }
    public static function give(K<Rock> k): string { return "rocks"; }
}
class Sub extends Taker { public constructor() : super(new K<>(new Dog())) { } }

// The constructor of a `new Two<>(...)` that gives what is expected.
class Two<T> {
    public string made;
    public constructor(T a) { this.made = "T"; }
    public constructor(K<T> a) { this.made = "K<T>"; }
}
class Both<T> {
    public string made;
    public constructor(T a, T b) { this.made = "T T"; }
    public constructor(Dog a, Cat b) { this.made = "Dog Cat"; }
}

Dog dog = new Dog();
Cat cat = new Cat();
Rock rock = new Rock();
bool yes = true;
print(f(new K<>(dog)) + ", " + f(boxOf(dog)) + ", " + f(new K<>(rock)) + ", " + f(boxOf(rock)) + ", " + f(5));
print(f(yes ? new K<>(dog) : new K<>(cat)));
print(g(new K<>(dog)) + ", " + g(boxOf(dog)) + ", " + g(new K<>(cat)));
print(h(new K<>(dog)) + ", " + h(boxOf(dog)));
print(p(new Pair<>(dog, rock)) + ", " + p(pairOf(dog, rock)));
Taker taker = new Taker(new K<>(dog));
print(taker.made + " " + new Taker(boxOf(rock)).made + " " + new Sub().made);
print(taker.take(new K<>(dog), 1) + ", " + taker.take(boxOf(cat), 1) + ", " + taker.take(new K<>(rock), 1));
print(Taker::give(new K<>(dog)) + ", " + Taker::give(boxOf(dog)));

Two<Animal> two = new Two<>(dog);
Two<Animal> ofBox = new Two<>(new K<>(dog));
Two<K<Animal>> ofBoxes = new Two<>(new K<>(dog));
print(two.made + " " + ofBox.made + " " + ofBoxes.made + " " + (ofBox isClassOf Two<Animal>) + " " + (ofBoxes isClassOf Two<K<Animal>>));
print(((Two<Animal>) new Two<>(new K<>(dog))).made + " " + new Two<Animal>(new K<Animal>(dog)).made);
Both<Animal> both = new Both<>(dog, cat);
Both<Animal> other = new Both<>(cat, dog);
print(both.made + " " + new Both<Animal>(dog, cat).made + " " + other.made);
