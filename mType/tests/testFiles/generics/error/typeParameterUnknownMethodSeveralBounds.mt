interface Named { function name(): string; }
interface Sized { function size(): int; }

// The bound of `Second` is `First`, which has two.
class Pair<First extends Named, First extends Sized, Second extends First> {
    private Second value;
    constructor(Second value) { this.value = value; }
    public function show(): string { return this.value.name() + this.value.size() + this.value.weight(); }
}
