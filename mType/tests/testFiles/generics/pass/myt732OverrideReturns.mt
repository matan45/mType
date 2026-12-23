// MYT-732: an override may return a subtype, and a non-null value where the
// parent may return null.
class Apple { public function name(): string { return "apple"; } }
class Gala extends Apple { public function name(): string { return "gala"; } }
class Bag<T> { }
class Sack<T> extends Bag<T> { }

class Tray<T> {
    T item;
    public constructor(T item) { this.item = item; }
    public function first(): T { return this.item; }
    public function maybe(): T? { return null; }
    public function pack(): Bag<T> { return new Bag<T>(); }
    public function self(): Tray<T> { return this; }
    public function any(): Object { return this; }
    public function <U> echo(U x): U { return x; }
    public function async later(): Promise<T> { return this.item; }
}

class Sub extends Tray<Apple> {
    public constructor() : super(new Apple()) { }
    public function first(): Gala { return new Gala(); }
    public function maybe(): Gala { return new Gala(); }
    public function pack(): Sack<Apple> { return new Sack<Apple>(); }
    public function self(): Sub { return this; }
    public function any(): Gala { return new Gala(); }
    public function <V> echo(V x): V { return x; }
    public function async later(): Promise<Gala> { return new Gala(); }
}

Tray<Apple> tray = new Sub();
print(tray.first().name());
Apple? maybe = tray.maybe();
print(maybe != null ? maybe.name() : "none");
print(tray.pack() isClassOf Sack);
print(tray.self() isClassOf Sub);
print(tray.any() isClassOf Gala);
print(tray.echo<Apple>(new Gala()).name());
Apple later = await tray.later();
print(later.name());
