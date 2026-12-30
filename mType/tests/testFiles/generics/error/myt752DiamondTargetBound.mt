// MYT-752: also when the target says it, for another class.
class Animal { public constructor() { } }
class Dog extends Animal { public constructor() : super() { } }
class Rock { public constructor() { } }
class K<T> { public T v; public constructor(T v) { this.v = v; } }
class Pets<T extends Animal> extends List<T> { public constructor() : super() { } }
class List<T> { public constructor() { } }
List<Rock> pets = new Pets<>();
