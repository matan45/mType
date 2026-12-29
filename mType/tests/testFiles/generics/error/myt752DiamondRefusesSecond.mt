// MYT-752: one of the arguments is no Animal.
class Animal { public constructor() { } }
class Dog extends Animal { public constructor() : super() { } }
class Rock { public constructor() { } }
class Pair<T> { public constructor(T a, T b) { } }

Pair<Animal> pair = new Pair<>(new Dog(), new Rock());
