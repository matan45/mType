// The library's src/Shared.mt again. Accepted: it is one declaration, in the
// program and in the library (MYT-718).

interface Labelled<E> { function label(E item): string; }

class Shared implements Labelled<Shared> {
    public static final int LIMIT = 3;
    private int size = 1;
    public constructor() {}
    public function label(Shared text): string { return "label " + text.size + this.size + Shared::LIMIT; }
}
