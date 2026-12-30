// MYT-752 (1): the value is read as the interface first.
class Num { public constructor() { } }
interface Source<T> { function get(): T; }
class Box<T> implements Source<T> {
    public T item;

    public constructor(T item) { this.item = item; }

    @Override
    public function get(): T { return this.item; }
}

function <T> source(T item): Source<T> { return new Box<Num>(new Num()); }

print(source<Object>(new Object()).get() != null);
