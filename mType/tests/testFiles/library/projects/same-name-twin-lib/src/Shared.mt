// The Shared.mt of same-name-lib again: two libraries may have one declaration
// (MYT-718).

interface Labelled<E> { function label(E item): string; }

class Shared implements Labelled<Shared> {
    public static final int LIMIT = 3;
    private int size = 1;
    public constructor() {}
    public function label(Shared text): string { return "label " + text.size + this.size + Shared::LIMIT; }
}
