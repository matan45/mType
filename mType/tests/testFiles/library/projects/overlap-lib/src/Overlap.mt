// A library whose calls overlap with each other and with the calls of the
// program (LibraryTestSuite_Overlap.cpp).
import * from "primitives/Int.mt";
import * from "exceptions/IllegalStateException.mt";

interface Job { function async run(int n): Promise<Int>; }

class LibCalls {
    public static string text = "";
    private int factor = 1;

    public constructor(int factor) { this.factor = factor; }

    public static function note(string entry): void { LibCalls::text = LibCalls::text + entry + " "; }

    public static function async step(int n, int ms): Promise<Int> {
        LibCalls::note("lib" + n);
        await delay(ms);
        LibCalls::note("lib" + n + "+");
        if (n == 9) { throw new IllegalStateException("lib step 9"); }
        return new Int(n);
    }

    // Calls back into the program, twice at once.
    public function async both(Job job, int n): Promise<Int> {
        Promise<Int> one = job.run(n);
        Promise<Int> two = job.run(n + 1);
        LibCalls::note("both");
        return new Int(((await one).getValue() + (await two).getValue()) * this.factor);
    }
}
