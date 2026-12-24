// MYT-744: no overload takes a lambda with two parameters.
interface Num { function run(int n): int; }
interface Zero { function get(): int; }
class Runner {
    public constructor(Num f) { }
    public constructor(Zero f) { }
}

Runner runner = new Runner((a, b) -> a);
