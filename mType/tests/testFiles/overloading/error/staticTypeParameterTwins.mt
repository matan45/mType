// Two static methods of one class that differ in the name of a type parameter
// only: neither hides the other, so a call cannot choose.
class Part { public constructor() { } }
class Pair {
    public static function <T> f(T value): string { return "first"; }
    public static function <U> f(U value): string { return "second"; }
}
print(Pair::f(new Part()));
