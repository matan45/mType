// MYT-752: a K<Dog> is no K<Animal>, so it does not fit a K<K<Animal>>.
class Animal { public constructor() { } }
class Dog extends Animal { public constructor() : super() { } }
class K<T> { public T v; public constructor(T v) { this.v = v; } }

K<Dog> dogs = new K<>(new Dog());
K<K<Animal>> k = new K<>(dogs);
