// The library side of LibraryTestSuite_GenericArguments.cpp.
class Apple { public int grams = 1; public constructor() { } }
class Pear { public constructor() { } }
class Bag<T> { public constructor() { } }
class Two<A, B> { public constructor() { } }

// MYT-732
class LibTray<T> {
    public constructor() { }
    public function take(Two<T, T> x): string { return "tray"; }
    public function <U> own(Bag<U> x): string { return "tray"; }
    public function make(): Bag<T> { return new Bag<T>(); }
    public final function keep(Bag<T> x): string { return "tray"; }
}

// MYT-727
class LibHolder<T> {
    public T value;
    public constructor(T value) { this.value = value; }
    public function get(): T { return this.value; }
    public function set(T value): void { this.value = value; }
}

// MYT-728
@AllArgsConstructor @Getter @Builder
class LibCrate<T> { private T item; private Apple? note; }

// MYT-731
interface LibNamed { function name(): string; }
class LibBounded<T extends LibNamed> { public T? item; public constructor() { } }

// MYT-740
interface LibSized { function size(): int; }
class LibBoth<T extends LibNamed, T extends LibSized> {
    public T item;
    public constructor(T item) { this.item = item; }
    public function <U extends LibNamed, U extends LibSized> join(U other): string {
        return this.item.name() + other.size();
    }
}
function <T extends LibNamed, T extends LibSized> libDescribe(T one): string { return one.name() + one.size(); }

// MYT-744
interface LibLoader<T> { function load(int n): Promise<T>; }
class LibShop {
    public constructor() { }
    public function async fetch(int n): Promise<Apple> { return new Apple(); }
    public function order(LibLoader<Apple> loader): Promise<Apple> { return loader.load(2); }
}
interface LibGrower { function grow(int n): Apple; }
function libGrams(Apple a): int { return a.grams; }
function libGrow(LibGrower grower): int { return grower.grow(3).grams; }
function <T> libSame(T value): T { return value; }
function <T> libPut(LibHolder<T> holder, T value): void { holder.set(value); }

// MYT-43, MYT-752
interface LibMaker { function <T extends LibNamed> hold(T item): LibHolder<T>; }
class LibHolders implements LibMaker {
    public constructor() { }
    public function <T extends LibNamed> hold(T item): LibHolder<T> { return new LibHolder<T>(item); }
}
