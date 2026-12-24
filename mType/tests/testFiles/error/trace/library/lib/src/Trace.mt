// MYT-743: the library half of TraceConsumer.
import * from "exceptions/Exception.mt";
import * from "exceptions/IndexOutOfBoundsException.mt";

interface Step { function apply(int n): int; }

class Trace {
    protected int[] cells;
    public constructor(int size) { this.cells = new int[size]; }
    public function at(int index): int { return this.cells[index] + index; }
    public static function sum(Trace trace, int first, int end): int {
        int sum = 0;
        for (int i = first; i < end; i++) { sum = sum + trace.at(i); }
        return sum;
    }
    public static function deep(Step step, int depth, int n): int {
        if (depth == 0) { return step.apply(n); }
        int below = Trace::deep(step, depth - 1, n);
        return below + 1;
    }
    public static function check(int n, int limit): int {
        if (n >= limit) { throw new Exception("library: " + n); }
        return n;
    }
}
