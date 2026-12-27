// MYT-752: a `new K<>(...)` is checked against the result it is returned as.
class Animal { public constructor() { } }
class Dog extends Animal { public constructor() : super() { } }
class Rock { public constructor() { } }
class K<T> { public T v; public constructor(T v) { this.v = v; } }
function make(): K<Dog> { return new K<>(new Rock()); }
make();
