// MYT-687: main of a standalone program fails after a wait: the program reports
// it and its exit code is not 0.
import * from "primitives/Int.mt";
import * from "exceptions/IllegalStateException.mt";

@EntryPoint
class App {
    public static function async main(string[] args): Promise<void> {
        print("main starts");
        await delay(5);
        throw new IllegalStateException("main failed late");
    }
}
