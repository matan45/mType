// MYT-752: as for a call of a generic function, a K<Dog> is no K<Animal>: that is `new K<Animal>(...)`.
class Animal { public constructor() { } }
class Dog extends Animal { public constructor() : super() { } }
class Rock { public constructor() { } }
class K<T> { public T v; public constructor(T v) { this.v = v; } }
K<Animal> k = new K<>(new Dog());
