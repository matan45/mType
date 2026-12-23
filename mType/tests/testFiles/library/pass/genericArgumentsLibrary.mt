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
