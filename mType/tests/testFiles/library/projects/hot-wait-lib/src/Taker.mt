// MYT-694: a library function that is hot, so compiled, and then waits for a
// promise of the program (LibraryTestSuite_Waits.cpp).
import * from "primitives/Int.mt";

interface Source {
    function next(int i): Promise<Int>;
}

class Taker {
    public static string trace = "";
    private int taken = 0;

    public static function note(string who, int i): void {
        if (i >= 150) { Taker::trace = Taker::trace + who + i + " "; }
    }

    public function async take(Source source, int i): Promise<Int> {
        int doubled = i * 2;
        Int value = await source.next(i);
        this.taken = this.taken + 1;
        Taker::note("L", i);
        return new Int(value.getValue() + doubled + this.taken);
    }

    public static function async late(int i): Promise<Int> {
        if (i >= 150) { await delay(0); }
        return new Int(i);
    }
}
