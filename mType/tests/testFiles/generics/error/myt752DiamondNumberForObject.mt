// MYT-752: a number is no Object: `new Pair<Object>(dog, 5)` is an error too.
class Dog { public constructor() { } }
class Pair<T> { public constructor(T a, T b) { } }

Pair<Object> pair = new Pair<>(new Dog(), 5);
