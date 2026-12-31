// The harness of the exe tests (MYT-683): the program prints what is expected,
// the report of its error included, and ends with exit code 1.
import * from "exceptions/IllegalStateException.mt";

@EntryPoint
class App {
    public static function main(string[] args): void {
        print("result 7");
        throw new IllegalStateException("too late");
    }
}
