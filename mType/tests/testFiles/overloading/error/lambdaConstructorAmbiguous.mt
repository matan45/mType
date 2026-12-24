// MYT-744: the first constructor ran, whichever interface was meant.
interface Num { function run(int n): int; }
interface Other { function other(int n): int; }
class Runner {
    public constructor(Num f) { }
    public constructor(Other f) { }
}

Runner chosen = new Runner((Other) (x -> x));
Runner runner = new Runner(x -> x);
