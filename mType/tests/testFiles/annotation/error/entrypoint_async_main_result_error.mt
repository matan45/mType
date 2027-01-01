// MYT-699: an async main returns Promise<void>: a program has no other result
// Expected: Error - @EntryPoint requires a static main
import { Int } from "../../lib/primitives/Int.mt";

@EntryPoint
class App {
    public static function async main(string[] args): Promise<Int> {
        await delay(1);
        return new Int(1);
    }
}
