// MYT-752: the argument of `new K<>(...)` says what T is, the target what it has to be.
class Animal { public constructor() { } }
class Dog extends Animal { public constructor() : super() { } }
class Rock { public constructor() { } }
class K<T> { public T v; public constructor(T v) { this.v = v; } }
K<Dog> k = new K<>(new Rock());
