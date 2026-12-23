// MYT-718: every overload of a library's function can be called, also beside
// an overload of the program, with its own result type.
import lib "SameNameLib";

function kind(int a): int { return a + 1; }

@EntryPoint
class App {
    public static function main(string[] args): void {
        print(pick(1) + ", " + pick("a"));
        string text = kind("a");
        int number = kind(1);
        print(text + ", " + number);
    }
}
