// MYT-718: Shared as the library declares it, but a class of its own: the
// library's is declared in Shared.mt. Its code and values may be others.
interface Labelled<T> { function label(T item): string; }

class Shared implements Labelled<Shared> {
    public static final int LIMIT = 99;
    private int size = 1;
    public constructor() {}
    public function label(Shared item): string { return "label " + item.size + this.size + Shared::LIMIT; }
}

class App {
    public static function main(): void { print(new Shared().label(new Shared())); }
}
