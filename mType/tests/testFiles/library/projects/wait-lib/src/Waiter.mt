// A library whose functions wait for real (LibraryTestSuite_Waits.cpp). The
// code here has other offsets than the program that calls it.
import * from "primitives/Int.mt";

class LibWaiter {
    public int calls = 0;

    public static function async step(int i): Promise<Int> {
        if (i >= 300) { await delay(1); }
        return new Int(i);
    }

    public function async sum(int first, int count): Promise<Int> {
        int total = 0;
        for (int i = first; i < first + count; i++) {
            total = total + (await LibWaiter::step(i)).getValue();
            this.calls = this.calls + 1;
        }
        return new Int(total);
    }
}
