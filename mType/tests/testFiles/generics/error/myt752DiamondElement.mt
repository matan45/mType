// MYT-752: so is each one in an array literal.
class Animal { public constructor() { } }
class Dog extends Animal { public constructor() : super() { } }
class Rock { public constructor() { } }
class K<T> { public T v; public constructor(T v) { this.v = v; } }
K<Dog>[] row = [new K<>(new Dog()), new K<>(new Rock())];
