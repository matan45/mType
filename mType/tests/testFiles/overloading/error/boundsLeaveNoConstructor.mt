// MYT-750: the type arguments of the diamond are out of the class's bounds with
// either constructor.
class Animal { public constructor() { } }
class Dog extends Animal { public constructor() : super() { } }
class Rock { public constructor() { } }
class Pair<T extends Animal> {
    public constructor(T a, int b) { }
    public constructor(T a, float b) { }
}
Pair<Dog> pair = new Pair<>(new Rock(), 2);
