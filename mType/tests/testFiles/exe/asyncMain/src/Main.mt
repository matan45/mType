// MYT-699: a standalone program whose main is async: it waits for one call
// after the other, and sees the rejection of one.
import * from "primitives/Int.mt";
import * from "exceptions/Exception.mt";

function async twice(int n): Promise<Int> {
    await delay(2);
    if (n < 0) {
        throw new Exception("not " + n);
    }
    return new Int(n * 2);
}

@EntryPoint
class App {
    public static function async main(string[] args): Promise<void> {
        print("arguments: " + args.length);
        print("twice 4 = " + (await twice(4)).getValue());
        try {
            await twice(-1);
        } catch (Exception e) {
            print("caught: " + e.getMessage());
        }
        print("main ends");
    }
}
