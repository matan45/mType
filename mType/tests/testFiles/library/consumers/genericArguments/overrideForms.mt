// MYT-732: every override matches the library method.
class Sub extends LibTray<Apple> {
    public function take(Two<Apple, Apple> x): string { return "sub"; }
    public function <V> own(Bag<V> x): string { return "sub"; }
    public function make(): Bag<Apple> { return new Bag<Apple>(); }
}
