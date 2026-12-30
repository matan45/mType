// MYT-752: the target counts only when every argument fits it. A Box is
// invariant: a Box<Dog> is no Box<Animal>.
class Animal { public constructor() { } }
class Dog extends Animal { public constructor() : super() { } }
class Box<T> { public T item; public constructor(T item) { this.item = item; } }
function <T> boxOf(T item): Box<T> { return new Box<T>(item); }

Box<Dog> dogs = new Box<Dog>(new Dog());
Box<Box<Animal>> box = boxOf(dogs);
