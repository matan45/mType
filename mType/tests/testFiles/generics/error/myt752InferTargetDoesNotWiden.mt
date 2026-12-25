// MYT-752 (6): T is Dog, and a Box<Dog> is no Box<Animal>.
class Animal { public constructor() { } }
class Dog extends Animal { public constructor() : super() { } }
class Box<T> { public T item; public constructor(T item) { this.item = item; } }

function <T> boxOf(T item): Box<T> { return new Box<T>(item); }

Box<Animal> box = boxOf(new Dog());
