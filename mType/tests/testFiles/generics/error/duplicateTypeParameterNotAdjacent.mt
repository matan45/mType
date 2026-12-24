// MYT-740: a further bound stands directly after the parameter it belongs to.
interface Named { function name(): string; }
interface Sized { function size(): int; }
interface Shelf<T extends Named, U, T extends Sized> { function get(): T; }
print("unreachable");
