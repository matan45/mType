// MYT-752: nor is a Dog[] an Animal[]: `new Row<Animal>(dogs)` is an error too.
class Animal { public constructor() { } }
class Dog extends Animal { public constructor() : super() { } }
class Row<T> { public T[] all; public constructor(T[] all) { this.all = all; } }

Dog[] dogs = [new Dog()];
Row<Animal> row = new Row<>(dogs);
