// MYT-752: one of the arguments is no Animal.
class Animal { public constructor() { } }
class Dog extends Animal { public constructor() : super() { } }
class Rock { public constructor() { } }
class Pair<T> { public constructor(T a, T b) { } }
function <T> pairOf(T a, T b): Pair<T> { return new Pair<T>(a, b); }

Pair<Animal> pair = pairOf(new Dog(), new Rock());
