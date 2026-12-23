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
