// MYT-750: `new Pair<>(...)` takes the type arguments from the arguments. A
// constructor that they put out of the bounds of the class is no candidate.
// PairLast declares the constructors the other way round.
class Animal { public constructor() { } }
class Dog extends Animal { public constructor() : super() { } }
class Rock { public constructor() { } }

class Pair<T extends Animal, U> {
    public string made;
    public constructor(T a, int b) { this.made = "T"; }
    public constructor(U a, float b) { this.made = "U"; }
}
class PairLast<T extends Animal, U> {
    public string made;
    public constructor(U a, float b) { this.made = "U"; }
    public constructor(T a, int b) { this.made = "T"; }
}

// What the target says counts, not a guess from the arguments: [dog, animal]
// fits a Row<Animal, Rock>, and R is Animal with a Box<Animal> beside a Dog.
class Row<T extends Animal, U> {
    public string made;
    public constructor(U[] a, float b) { this.made = "U[]"; }
    public constructor(T[] a, int b) { this.made = "T[]"; }
}
class Box<T> { public T item; public constructor(T item) { this.item = item; } }
class Boxed<A extends Box<R>, R> {
    public string made;
    public constructor(A a, R b, int c) { this.made = "R"; }
    public constructor(string a, R b, int c) { this.made = "string"; }
}

class RockPair extends Pair<Dog, Rock> {
    public constructor(Rock rock) : super(rock, 2) { }
    public constructor(Dog dog) : super(dog, 2) { }
}

Dog dog = new Dog();
Rock rock = new Rock();
Pair<Dog, Rock> first = new Pair<>(rock, 2);
PairLast<Dog, Rock> last = new PairLast<>(rock, 2);
print(first.made + " " + last.made);
first = new Pair<>(dog, 2);
last = new PairLast<>(dog, 2);
print(first.made + " " + last.made);
print(new Pair<Dog, Rock>(rock, 2).made + " " + new PairLast<Dog, Rock>(rock, 2).made);
print(new Pair<Dog, Rock>(dog, 2).made + " " + new PairLast<Dog, Rock>(dog, 2).made);
print(new RockPair(rock).made + " " + new RockPair(dog).made);
Row<Animal, Rock> row = new Row<>([dog, new Animal()], 2);
Row<Animal, Rock> rocks = new Row<>([rock], 2);
Row<Animal, Rock> empty = new Row<>([], 2);
print(row.made + " " + rocks.made + " " + empty.made);
Boxed<Box<Animal>, Animal> boxed = new Boxed<>(new Box<Animal>(dog), dog, 2);
print(boxed.made);
