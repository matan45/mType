// MYT-752: what a program that uses a library knows of its type parameters.
class Named { public string name; public constructor(string name) { this.name = name; } }
class Badge extends Named { public constructor(string name) : super(name) { } }
class Pear { public constructor() { } }
class Box<E> { public E? item; public constructor(E? item) { this.item = item; } }

// Called with a lambda for `same`, nothing says what T is.
interface Same<T> { function of(T one): T; }
interface Caster {
    function <T> castsToBox(Object o, Same<T> same): bool;
    function <T> isBox(Object o, Same<T> same): bool;
    function <T> box(Same<T> same): Object;
}
class PlainCaster implements Caster {
    public constructor() { }
    public function <T> castsToBox(Object o, Same<T> same): bool { Box<T> box = (Box<T>) o; return true; }
    public function <T> isBox(Object o, Same<T> same): bool { return o isClassOf Box<T>; }
    public function <T> box(Same<T> same): Object { return new Box<T>(null); }
}

function <T extends Named> nameOf(T item): string { return item.name; }
function <T extends Named> namesOf(T[] items): string {
    string names = "";
    for (int i = 0; i < items.length; i++) { names = names + items[i].name; }
    return names;
}
function <A, B extends Named> second(A first, B second): B { return second; }
