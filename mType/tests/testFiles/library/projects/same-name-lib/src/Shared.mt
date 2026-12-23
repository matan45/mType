// Repeated by same-name-consumer/src/Shared.mt, with other comments: the same
// declaration in a file of the same name, as a standard library class is.
interface Labelled<T> { function label(T item): string; }

class Shared implements Labelled<Shared> {
    public static final int LIMIT = 3;
    private int size = 1;
    public constructor() {}
    public function label(Shared item): string { return "label " + item.size + this.size + Shared::LIMIT; }
}

class SharedUser {
    public static function use(): string {
        Shared shared = new Shared();
        Labelled<Shared> labelled = shared;
        return "library " + labelled.label(shared);
    }
}
