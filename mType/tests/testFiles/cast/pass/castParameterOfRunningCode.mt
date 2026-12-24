// MYT-741: the T of a cast is the one of the code that runs it: of the
// function that made a lambda, whoever calls it, and of an async function
// also after it was suspended.
import * from "../../lib/exceptions/Exception.mt";
import * from "../../lib/exceptions/ClassCastException.mt";
import * from "../../lib/primitives/String.mt";

class Apple { public constructor() { } }
class Pear { public constructor() { } }
class Box<T> { public T? item; public constructor(T? item) { this.item = item; } }
class Pair<K, V> { public K? key; public V? value; public constructor() { } }

interface Test { function run(Object o): string; }

function <T> maker(): Test {
    return o -> {
        try { T one = (T) o; Box<T> b = new Box<T>(one); Object again = b; Box<T> c = (Box<T>) again; return "yes"; }
        catch (ClassCastException e) { return e.getMessage(); }
    };
}
function <T> caller(Test test, Object o): string { return test.run(o); }

class Base<T> {
    public string made;
    public constructor(Object o) {
        try { T one = (T) o; T[] row = (T[]) new T[1]; this.made = "yes"; }
        catch (ClassCastException e) { this.made = e.getMessage(); }
    }
}
class Middle<U, T> extends Base<U> { public constructor(Object o) : super(o) { } }
class Low<T> extends Middle<Apple, T> { public constructor(Object o) : super(o) { } }

function async <T> later(Object o): Promise<String> {
    await delay(1);
    try { T one = (T) o; Box<T> b = (Box<T>) new Box<T>(one); return "yes"; }
    catch (ClassCastException e) { return e.getMessage(); }
}

Test apples = maker<Apple>();
print(caller<Pear>(apples, new Apple()));
print(caller<Pear>(apples, new Pear()));
print(new Low<Pear>(new Apple()).made);
print(new Low<Pear>(new Pear()).made);
function async main(): Promise<void> {
    print(await later<Apple>(new Apple()));
    print(await later<Apple>(new Pear()));
}
main();
