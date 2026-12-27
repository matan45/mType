// MYT-752: what `new Pet<>(...)` finds for T has to be in its bound.
class Animal { public constructor() { } }
class Dog extends Animal { public constructor() : super() { } }
class Rock { public constructor() { } }
class K<T> { public T v; public constructor(T v) { this.v = v; } }
class Pet<T extends Animal> { public constructor(T pet) { } }
Object pet = new Pet<>(new Rock());
