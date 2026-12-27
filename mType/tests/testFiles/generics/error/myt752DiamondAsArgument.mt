// MYT-752: a `new K<>(...)` is checked against the parameter it is for.
class Animal { public constructor() { } }
class Dog extends Animal { public constructor() : super() { } }
class Rock { public constructor() { } }
class K<T> { public T v; public constructor(T v) { this.v = v; } }
function take(K<Dog> k): void { }
take(new K<>(new Animal()));
