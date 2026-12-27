// MYT-752: the target says that T is a Dog, which is not null.
class Animal { public constructor() { } }
class Dog extends Animal { public constructor() : super() { } }
class Rock { public constructor() { } }
class K<T> { public T v; public constructor(T v) { this.v = v; } }
K<Dog> k = new K<>(null);
