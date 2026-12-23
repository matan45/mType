import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";
function describe(string s): string { return "string " + s; }
function describe(int i): int { return i * 2; }
function twice(Int i): int { return i.getValue() * 2; }
function half(int i): int { return i / 2; }

class User {
    // Not the free function: another number of parameters.
    public static function describe(int a, int b): int { return a + b; }

    public function run(): void {
        string text = describe("a");
        int number = describe(4);
        print(text);
        print(number + 1);
        print(describe(1, 2));
        int n = 6;
        print(twice(n));
        print(half(new Int(8)));
    }

    public static function runStatic(): void {
        string text = describe("b");
        int number = describe(5);
        print(text + number);
    }
}

function main(): void {
    new User().run();
    User::runStatic();
}

main();
