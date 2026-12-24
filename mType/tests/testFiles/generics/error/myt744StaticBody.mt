// MYT-744: nothing would bind the type parameter.
class Two<T, U> {
    public constructor() { }
    public static function <V> test(V value, Object other): bool { return other isClassOf U; }
}
