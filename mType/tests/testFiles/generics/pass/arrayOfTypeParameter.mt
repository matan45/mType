// `new T[n]` in generic code is an array of what T stands for in that call. It
// recorded the name T, so `isClassOf Apple[]` was false for it.
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/collections/ArrayList.mt";

class Apple { public constructor() { } }
class Pear { public constructor() { } }
class Pair<A, B> { public constructor() { } }

interface Make { function run(): Object; }

function <T> made(): Object { return new T[2]; }
function <T> grid(): Object { return new T[2][3]; }
function <T> rows(): Object { return new T[2][]; }
function <T> later(): Make { return () -> new T[1]; }
function <A, B> pairs(): Object { return new Pair<B, A>[1]; }

class Shelf<T> {
    public constructor() { }
    public function items(): Object { return new T[1]; }
}
class Swapped<T, U> extends Shelf<U> {
    public constructor() { }
    public function both(): Object { return new Pair<T, U>[1]; }
}

function kinds(Object o): string {
    return (o isClassOf Apple[]) + " " + (o isClassOf Pear[]) + " " + (o isClassOf Apple[][]);
}

print("function " + kinds(made<Apple>()) + " | " + kinds(made<Pear>()));
print("nullable " + kinds(made<Apple?>()));
print("array " + kinds(made<Apple[]>()));
print("grid " + kinds(grid<Apple>()) + " | " + kinds(rows<Apple>()));
print("lambda " + kinds(later<Pear>().run()));
print("class " + kinds(new Shelf<Apple>().items()));
print("inherited " + kinds(new Swapped<Pear, Apple>().items()));
Object two = new Swapped<Pear, Apple>().both();
print("pairs " + (two isClassOf Pair<Pear, Apple>[]) + " " + (two isClassOf Pair<Apple, Pear>[]));
Pair<Pear, Apple>[] cast = (Pair<Pear, Apple>[]) two;
print("cast " + cast.length);
print("pairs " + (pairs<Apple, Pear>() isClassOf Pair<Pear, Apple>[]));
ArrayList<Apple> list = new ArrayList<Apple>();
list.add(new Apple());
print("list " + kinds(list.toArray()));

// Compiled, and small enough to be inlined into a generic caller.
class Caller<T> {
    public constructor() { }
    public function count(Shelf<Apple> shelf, int n): int {
        int apples = 0;
        for (int i = 0; i < n; i++) {
            if (shelf.items() isClassOf Apple[]) { apples++; }
            if (made<T>() isClassOf Pear[]) { apples++; }
        }
        return apples;
    }
}
print(new Caller<Pear>().count(new Shelf<Apple>(), 5000));
