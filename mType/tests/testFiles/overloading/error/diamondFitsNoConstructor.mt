// MYT-752: no constructor of the class gives a K<Dog> for these arguments.
class Animal { public constructor() { } }
class Dog extends Animal { public constructor() : super() { } }
class Rock { public constructor() { } }
class K<T> {
    public constructor(T a, int b) { }
    public constructor(T a, float b) { }
}
K<Dog> k = new K<>(new Rock(), 2);
