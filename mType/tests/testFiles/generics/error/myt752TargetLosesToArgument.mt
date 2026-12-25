// MYT-752: the arguments decide first. The target binds only what they leave
// open, so this is an error like `Box<Animal> b = boxOf(new Dog());`.
class Animal { public constructor() { } }
class Dog extends Animal { public constructor() : super() { } }
class Box<T> { public T item; public constructor(T item) { this.item = item; } }
function <T> boxOf(T item): Box<T> { return new Box<T>(item); }

Box<Animal> box = new Box<Animal>(new Dog());
box = boxOf(new Dog());
