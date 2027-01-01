// The deadline of the test harness (MYT-683): a method that native code calls
// never gives control back.
import * from "../lib/reflect/Class.mt";

class Endless {
    public constructor() { }
    public function run(): void {
        int n = 0;
        while (true) { n = n + 1; }
    }
}

print("before");
Class::forName("Endless").getMethod("run", 0).invoke(new Endless(), []);
